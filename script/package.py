import argparse
import os
import platform
import subprocess
import sys
import zipfile

RootPath = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DataPath = os.path.join(RootPath, "source", "data")
ShaderSourcePath = os.path.join(RootPath, "source", "code", "shaders")
ShaderBinaryPath = os.path.join(DataPath, "shaders")
ShaderFormats = "opengl3,spirv"
DefaultOutPath = os.path.join(RootPath, ".workspace", "package", "aamp")
IsWindows = platform.system() == "Windows"
ExeSuffix = ".exe" if IsWindows else ""
Executables = ["aamp" + ExeSuffix, "aamp-cli" + ExeSuffix]
DatName = "aamp.dat"

# Each variant is a (directory suffix, extra bam arguments) pair that is built and packaged to its own directory
Variants = [
	("", []),
	("-sse4", ["option=arch:sse4"]),
]

def GetBamCommand():
	if IsWindows:
		return [os.path.join(RootPath, "framework", "tools", "bam.exe")]
	return ["bam"]

def GetBamFlags():
	return ["--win-msvc-mode"] if IsWindows else []

def Run(Arguments):
	Process = subprocess.Popen(Arguments, cwd=RootPath)
	Process.wait()
	if Process.returncode != 0:
		sys.exit(Process.returncode)

# Returns a list of (name, bDefault) parsed from the output of bam info.targets=1
def ParseTargets(Output):
	Targets = []
	for Line in Output.splitlines():
		if not Line.startswith("- "):
			continue
		Name = Line[2:].strip()
		bDefault = Name.endswith(" (default)")
		if bDefault:
			Name = Name[:-len(" (default)")].strip()
		if Name:
			Targets.append((Name, bDefault))
	return Targets

def QueryTargets():
	Process = subprocess.run(GetBamCommand() + ["info.targets=1"] + GetBamFlags(), cwd=RootPath, capture_output=True, text=True)
	if Process.returncode != 0:
		sys.stdout.write(Process.stdout)
		sys.stderr.write(Process.stderr)
		sys.exit(Process.returncode)
	Targets = ParseTargets(Process.stdout)
	if not Targets:
		sys.exit("error: bam did not list any targets, use --target")
	return Targets

def ResolveTarget(Arguments):
	Targets = QueryTargets()

	# bam exits with 0 for an unknown target so it has to be checked here
	if Arguments.target is not None:
		if Arguments.target not in [Name for Name, _ in Targets]:
			sys.exit("error: unknown target '%s', available: %s" % (Arguments.target, ", ".join(Name for Name, _ in Targets)))
		return Arguments.target

	if len(Targets) == 1:
		return Targets[0][0]

	Names = [Name for Name, _ in Targets]
	if not sys.stdin.isatty():
		sys.exit("error: several targets available (%s), use --target" % ", ".join(Names))

	# Same prompt as bam uses for choices, by number or by name
	Choices = ", ".join("%d: %s" % (Index + 1, Name) for Index, Name in enumerate(Names))
	while True:
		try:
			Answer = input("> Select target [%s]: " % Choices).strip()
		except EOFError:
			sys.exit("error: no target selected, use --target")
		if Answer.isdigit() and 1 <= int(Answer) <= len(Names):
			return Names[int(Answer) - 1]
		if Answer in Names:
			return Answer
		print("invalid choice, try again:")

def BuildShaders(Target):
	# The shader compiler is a separate bam unit so it is not copied to the package
	Run(GetBamCommand() + ["config=optimized", "target=" + Target, "unit=shadercompiler"] + GetBamFlags())
	Compiler = os.path.join(RootPath, ".bam", "optimized", Target, "exe", "shadercompiler" + ExeSuffix)
	if not os.path.isfile(Compiler):
		sys.exit("error: bam did not produce '%s'" % Compiler)
	Run([Compiler, "-q", "-f=" + ShaderFormats, "-o=" + os.path.relpath(ShaderBinaryPath, RootPath), os.path.relpath(ShaderSourcePath, RootPath)])

def CollectDataFiles():
	Files = []
	for Directory, _, Names in os.walk(DataPath):
		for Name in Names:
			Pathname = os.path.join(Directory, Name)
			Files.append((os.path.relpath(Pathname, DataPath).replace(os.sep, "/"), Pathname))
	Files.sort()
	return Files

def ReadDatCrcs(Pathname):
	if not os.path.isfile(Pathname):
		return None
	with zipfile.ZipFile(Pathname) as Archive:
		return {Info.filename: Info.CRC for Info in Archive.infolist() if not Info.is_dir()}

def WriteDat(Pathname, Files):
	# Fixed timestamps and sorted entries keep the archive byte-identical between runs
	TempPathname = Pathname + ".tmp"
	with zipfile.ZipFile(TempPathname, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as Archive:
		for Name, SourcePathname in Files:
			Info = zipfile.ZipInfo(Name, date_time=(1980, 1, 1, 0, 0, 0))
			Info.compress_type = zipfile.ZIP_DEFLATED
			Info.external_attr = 0o644 << 16
			with open(SourcePathname, "rb") as File:
				Archive.writestr(Info, File.read(), zipfile.ZIP_DEFLATED, 9)
	os.replace(TempPathname, Pathname)

def PrintDatDiff(OldCrcs, NewCrcs):
	if OldCrcs is None:
		print("No previous %s to compare with" % DatName)
		return
	Added = sorted(set(NewCrcs) - set(OldCrcs))
	Removed = sorted(set(OldCrcs) - set(NewCrcs))
	Changed = sorted(Name for Name in set(NewCrcs) & set(OldCrcs) if NewCrcs[Name] != OldCrcs[Name])
	if not Added and not Removed and not Changed:
		print("%s content is unchanged" % DatName)
		return
	print("Compared to the previous %s:" % DatName)
	for Label, Names in (("added", Added), ("removed", Removed), ("changed", Changed)):
		for Name in Names:
			print("  %-8s%s" % (Label, Name))

def Main():
	Parser = argparse.ArgumentParser(description="Build aamp in release with the default options and with SSE4 and package each build with aamp.dat")
	Parser.add_argument("--out", default=DefaultOutPath, help="destination directory of the default build, the SSE4 build goes to the same path with -sse4 added (default: .workspace/package/aamp)")
	Parser.add_argument("--target", help="bam target to build, for example win or win-clang (default: ask if there are several)")
	Arguments = Parser.parse_args()

	Target = ResolveTarget(Arguments)
	print("Target: %s" % Target)

	# The executables of every variant are built to the same bam directory, so each is built and copied before the next
	OutPaths = []
	for Suffix, Options in Variants:
		OutPath = os.path.abspath(Arguments.out) + Suffix
		os.makedirs(OutPath, exist_ok=True)
		OutPaths.append(OutPath)

		print("")
		print("Building %s" % OutPath)

		# bam copies the executables to OutPath
		BuildArguments = ["config=release", "target=" + Target, "unit=cli,gui", "postcopy=" + OutPath] + Options
		Run(GetBamCommand() + BuildArguments + GetBamFlags())

		for Executable in Executables:
			if not os.path.isfile(os.path.join(OutPath, Executable)):
				sys.exit("error: bam did not produce '%s' in '%s'" % (Executable, OutPath))

	BuildShaders(Target)

	Files = CollectDataFiles()
	for OutPath in OutPaths:
		DatPathname = os.path.join(OutPath, DatName)
		OldCrcs = ReadDatCrcs(DatPathname)
		WriteDat(DatPathname, Files)

		print("")
		print("Packaged to %s" % OutPath)
		for Name in Executables + [DatName]:
			print("  %-14s%10d bytes" % (Name, os.path.getsize(os.path.join(OutPath, Name))))
		print("  %d files in %s" % (len(Files), DatName))
		PrintDatDiff(OldCrcs, ReadDatCrcs(DatPathname))

Main()
