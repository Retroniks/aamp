import argparse
import datetime
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile
from contextlib import ExitStack

RootPath = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DataPath = os.path.join(RootPath, "source", "data")
ShaderSourcePath = os.path.join(RootPath, "source", "code", "shaders")
ShaderBinaryPath = os.path.join(DataPath, "shaders")
ShaderFormats = "opengl3,spirv"
VersionHeaderPath = os.path.join(RootPath, "source", "code", "common", "common.h")
HostSystem = platform.system()
IsWindows = HostSystem == "Windows"
ExeSuffix = ".exe" if IsWindows else ""
GuiExecutable = "aamp" + ExeSuffix
# The CLI reads no data, so its package has the executable only
CliExecutable = "aamp-cli" + ExeSuffix
PkName = "aamp.pk"
AddonPath = "addons/"
ManifestPath = os.path.join(RootPath, "script", "create-package.json")

# Each variant pairs a package directory suffix with extra bam arguments.
Variants = [
	("-legacy-cpu", ["option=arch:sse4"]),
	("", []),
]

def ReadVersion():
	try:
		with open(VersionHeaderPath, encoding="ascii") as File:
			Header = File.read()
	except OSError as Error:
		sys.exit("error: could not read '%s': %s" % (VersionHeaderPath, Error))
	Match = re.search(r'^\s*#\s*define\s+A_VERSION\s+"([^"\r\n]+)"', Header, re.MULTILINE)
	if Match is None:
		sys.exit("error: A_VERSION string not found in '%s'" % VersionHeaderPath)
	return Match.group(1)

def GetBamCommand(Target):
	Bam = os.path.join(RootPath, "framework", "tools", "bam.exe") if IsWindows else "bam"
	Command = [Bam]
	if Target is not None:
		Command.append("target=" + Target)
	return Command

def GetBamFlags():
	return ["--win-msvc-mode"] if IsWindows else []

class Tee:
	# Writes text to a console stream and the log of the run
	def __init__(self, Stream, LogFile):
		self.Stream = Stream
		self.LogFile = LogFile

	def write(self, Text):
		self.Stream.write(Text)
		self.LogFile.write(Text.replace("\n", os.linesep).encode("utf-8", "replace"))
		self.LogFile.flush()
		return len(Text)

	def flush(self):
		self.Stream.flush()
		self.LogFile.flush()

	def WriteBytes(self, Data):
		self.Stream.flush()
		self.Stream.buffer.write(Data)
		self.Stream.buffer.flush()
		self.LogFile.write(Data)
		self.LogFile.flush()

def OpenLog():
	LogDirectory = os.path.join(RootPath, ".workspace", "package", "log")
	os.makedirs(LogDirectory, exist_ok=True)
	LogPathname = os.path.join(LogDirectory, "create-package-%s.log" % datetime.datetime.now().strftime("%Y%m%d-%H%M%S"))
	LogFile = open(LogPathname, "wb")
	sys.stdout = Tee(sys.stdout, LogFile)
	sys.stderr = Tee(sys.stderr, LogFile)
	print("Log: %s" % LogPathname)

def Run(Arguments):
	# Output of the tools goes to the log too
	Process = subprocess.Popen(Arguments, cwd=RootPath, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
	while True:
		Data = Process.stdout.read1(65536)
		if not Data:
			break
		sys.stdout.WriteBytes(Data)
	Process.wait()
	if Process.returncode != 0:
		sys.exit(Process.returncode)

def BuildShaders(Target, ToolPath):
	# Build the shader compiler separately from the packaged executables.
	os.makedirs(ToolPath)
	Run(GetBamCommand(Target) + ["config=optimized", "unit=shadercompiler", "postcopy=" + ToolPath] + GetBamFlags())
	Compiler = os.path.join(ToolPath, "shadercompiler" + ExeSuffix)
	if not os.path.isfile(Compiler):
		sys.exit("error: bam did not produce '%s'" % Compiler)
	Run([Compiler, "-q", "-f=" + ShaderFormats, "-o=" + os.path.relpath(ShaderBinaryPath, RootPath), os.path.relpath(ShaderSourcePath, RootPath)])

def CompileExclude(Pattern):
	# Matches a data path or a directory above it, ** matches any number of directories and * and ? match within one name
	Segments = Pattern.split("/")
	Regex = ""
	for Index, Segment in enumerate(Segments):
		Last = Index == len(Segments) - 1
		if Segment == "**":
			Regex += ".*" if Last else "(?:[^/]+/)*"
			continue
		for Character in Segment:
			if Character == "*":
				Regex += "[^/]*"
			elif Character == "?":
				Regex += "[^/]"
			else:
				Regex += re.escape(Character)
		if not Last:
			Regex += "/"
	return re.compile(Regex + "(?:/.*)?")

def ListDataFiles(Excludes):
	# List the data files that no exclude pattern matches and the patterns that matched a file
	Files = []
	UsedPatterns = set()
	for Directory, _, Names in os.walk(DataPath):
		for Name in Names:
			Pathname = os.path.join(Directory, Name)
			DataName = os.path.relpath(Pathname, DataPath).replace(os.sep, "/")
			Matches = [Pattern for Pattern, Regex in Excludes if Regex.fullmatch(DataName)]
			UsedPatterns.update(Matches)
			if not Matches:
				Files.append((DataName, Pathname))
	Files.sort()
	return Files, UsedPatterns

def ReadManifest():
	# Map each data directory in the manifest to its add-on pack and list the data files copied as they are next to the packs.
	try:
		with open(ManifestPath, encoding="utf-8") as File:
			Manifest = json.load(File)
	except (OSError, ValueError) as Error:
		sys.exit("error: could not read '%s': %s" % (ManifestPath, Error))

	# Exclude patterns are globs of paths in the data directory that leave the packs
	Excludes = []
	for Pattern in Manifest.get("exclude", []):
		Pattern = Pattern.strip("/")
		if not Pattern:
			sys.exit("error: exclude pattern is empty")
		Excludes.append((Pattern, CompileExclude(Pattern)))
	DataFiles, UsedPatterns = ListDataFiles(Excludes)
	for Pattern, _ in Excludes:
		if Pattern not in UsedPatterns:
			sys.exit("error: exclude pattern '%s' matches no file in '%s'" % (Pattern, DataPath))

	AddonDirectories = {}
	for Addon, Directories in sorted(Manifest["addons"].items()):
		for Directory in Directories:
			Directory = Directory.strip("/")
			Pathname = os.path.join(DataPath, Directory)
			if not Directory or not os.path.isdir(Pathname):
				sys.exit("error: add-on '%s' lists '%s', which is not a directory in '%s'" % (Addon, Directory, DataPath))
			if not any(Name.startswith(Directory + "/") for Name, _ in DataFiles):
				sys.exit("error: add-on '%s' lists '%s', which has no files that are not excluded" % (Addon, Directory))
			for Other, OtherAddon in AddonDirectories.items():
				if Directory == Other or Directory.startswith(Other + "/") or Other.startswith(Directory + "/"):
					sys.exit("error: add-on '%s' lists '%s', which overlaps '%s' of add-on '%s'" % (Addon, Directory, Other, OtherAddon))
			AddonDirectories[Directory] = Addon

	# A loose file is copied with its path from the data directory if it is in it and leaves the packs, else from the repository root
	DataPrefix = os.path.relpath(DataPath, RootPath).replace(os.sep, "/") + "/"
	LooseFiles = []
	for Source in Manifest.get("loose-files", []):
		Source = Source.strip("/")
		Pathname = os.path.join(RootPath, Source)
		if not Source or not os.path.isfile(Pathname):
			sys.exit("error: loose file '%s' is not a file in '%s'" % (Source, RootPath))
		InData = Source.startswith(DataPrefix)
		Name = Source[len(DataPrefix):] if InData else Source
		if InData:
			Addon = next((Addon for Directory, Addon in AddonDirectories.items() if Name.startswith(Directory + "/")), None)
			if Addon is not None:
				sys.exit("error: loose file '%s' is in a directory of add-on '%s'" % (Source, Addon))
			Pattern = next((Pattern for Pattern, Regex in Excludes if Regex.fullmatch(Name)), None)
			if Pattern is not None:
				sys.exit("error: loose file '%s' is excluded by '%s'" % (Source, Pattern))
		if any(Name == Other for Other, _, _ in LooseFiles):
			sys.exit("error: loose file '%s' is listed twice or has the package path '%s' of another loose file" % (Source, Name))
		LooseFiles.append((Name, Pathname, InData))
	return AddonDirectories, LooseFiles, Excludes

def CollectAddonArchives(AddonDirectories, LooseFiles, Excludes):
	Files, _ = ListDataFiles(Excludes)

	LooseDataNames = {Name for Name, _, InData in LooseFiles if InData}
	Archives = {PkName: []}
	for Name, Pathname in Files:
		if Name in LooseDataNames:
			continue
		Addon = next((Addon for Directory, Addon in AddonDirectories.items() if Name.startswith(Directory + "/")), None)
		Archive = PkName if Addon is None else AddonPath + Addon + ".pk"
		Archives.setdefault(Archive, []).append((Name, Pathname))
	return Archives

def ReadPkCrcs(Pathname):
	if not os.path.isfile(Pathname):
		return None
	with zipfile.ZipFile(Pathname) as Archive:
		return {Info.filename: Info.CRC for Info in Archive.infolist() if not Info.is_dir()}

def ReadPackageCrcs(OutPath):
	# Read the file CRCs for each pack in the package directory.
	Names = [PkName]
	AddonsPath = os.path.join(OutPath, AddonPath)
	if os.path.isdir(AddonsPath):
		Names += sorted(AddonPath + Entry for Entry in os.listdir(AddonsPath) if Entry.endswith(".pk"))
	Packs = {}
	for Name in Names:
		Crcs = ReadPkCrcs(os.path.join(OutPath, Name))
		if Crcs is not None:
			Packs[Name] = Crcs
	return Packs

def WritePk(Pathname, Files):
	# Fixed timestamps and sorted entries keep the archive byte-identical between runs.
	TempPathname = Pathname + ".tmp"
	with zipfile.ZipFile(TempPathname, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as Archive:
		for Name, SourcePathname in Files:
			Info = zipfile.ZipInfo(Name, date_time=(1980, 1, 1, 0, 0, 0))
			Info.compress_type = zipfile.ZIP_DEFLATED
			Info.external_attr = 0o644 << 16
			with open(SourcePathname, "rb") as File:
				Archive.writestr(Info, File.read(), zipfile.ZIP_DEFLATED, 9)
	os.replace(TempPathname, Pathname)

def PrintPkDiff(ArchiveName, OldCrcs, NewCrcs):
	if OldCrcs is None:
		print("No previous %s to compare with" % ArchiveName)
		return
	Added = sorted(set(NewCrcs) - set(OldCrcs))
	Removed = sorted(set(OldCrcs) - set(NewCrcs))
	Changed = sorted(Name for Name in set(NewCrcs) & set(OldCrcs) if NewCrcs[Name] != OldCrcs[Name])
	if not Added and not Removed and not Changed:
		print("%s content is unchanged" % ArchiveName)
		return
	print("Compared to the previous %s:" % ArchiveName)
	for Label, Names in (("added", Added), ("removed", Removed), ("changed", Changed)):
		for Entry in Names:
			print("  %-8s%s" % (Label, Entry))

def ValidateOutputPaths(Paths):
	ResolvedPaths = []
	for Pathname in Paths:
		if os.path.lexists(Pathname) and (os.path.islink(Pathname) or not os.path.isdir(Pathname)):
			sys.exit("error: package destination '%s' must be a directory" % Pathname)
		Resolved = os.path.normcase(os.path.realpath(Pathname)).rstrip(os.sep) + os.sep
		if any(Resolved.startswith(Other) or Other.startswith(Resolved) for Other in ResolvedPaths):
			sys.exit("error: package destinations must be different and must not contain one another")
		ResolvedPaths.append(Resolved)

def StagePackage(Destination, Stack):
	# Stage beside the destination so publishing can use a directory rename.
	Parent = os.path.dirname(Destination)
	os.makedirs(Parent, exist_ok=True)
	Staging = Stack.enter_context(tempfile.TemporaryDirectory(prefix=".aamp-package-", dir=Parent))
	Package = os.path.join(Staging, "package")
	os.mkdir(Package)
	return Package

def PublishPackages(Packages):
	Replaced = []
	try:
		for Destination, Package in Packages:
			Previous = os.path.join(os.path.dirname(Package), "previous")
			if os.path.isdir(Destination):
				os.replace(Destination, Previous)
			Replaced.append((Destination, Package, Previous))
			os.replace(Package, Destination)
	except OSError:
		for Destination, Package, Previous in reversed(Replaced):
			if os.path.isdir(Destination):
				os.replace(Destination, Package)
			if os.path.isdir(Previous):
				os.replace(Previous, Destination)
		raise

def Main():
	OpenLog()
	Version = ReadVersion()
	DefaultDirectory = ".workspace/package/aamp-" + Version
	DefaultCliDirectory = ".workspace/package/aamp-cli-" + Version
	Parser = argparse.ArgumentParser(description="Build aamp and aamp-cli in release for default and legacy CPUs (SSE4), package each aamp build with data and add-on packs and the loose files of the manifest and each aamp-cli build on its own")
	Parser.add_argument("--out", default=os.path.join(RootPath, DefaultDirectory), help="destination directory of the default aamp build, the legacy CPU build adds -legacy-cpu (default: " + DefaultDirectory + ")")
	Parser.add_argument("--cli-out", default=os.path.join(RootPath, DefaultCliDirectory), help="destination directory of the default aamp-cli build, the legacy CPU build adds -legacy-cpu (default: " + DefaultCliDirectory + ")")
	Parser.add_argument("--target", help="target passed to bam (uses bam's default if omitted)")
	Arguments = Parser.parse_args()

	if HostSystem in ("FreeBSD", "Linux") and platform.machine().lower() not in ("amd64", "x86_64"):
		sys.exit("error: FreeBSD and Linux packaging requires an x86-64 host")

	Target = Arguments.target
	print("Target: %s" % ("bam default" if Target is None else Target))

	AddonDirectories, LooseFiles, Excludes = ReadManifest()
	OutPaths = [os.path.abspath(Arguments.out) + Suffix for Suffix, _ in Variants]
	CliOutPaths = [os.path.abspath(Arguments.cli_out) + Suffix for Suffix, _ in Variants]
	ValidateOutputPaths(OutPaths + CliOutPaths)
	OldPacks = {OutPath: ReadPackageCrcs(OutPath) for OutPath in OutPaths}

	with ExitStack() as Stack:
		Staged = {Pathname: StagePackage(Pathname, Stack) for Pathname in OutPaths + CliOutPaths}
		for OutPath, CliOutPath, (_, Options) in zip(OutPaths, CliOutPaths, Variants):
			print("")
			print("Building %s and %s" % (OutPath, CliOutPath))
			BuildExecutables(Target, Staged[OutPath], Staged[CliOutPath], Options)
		BuildShaders(Target, os.path.join(os.path.dirname(Staged[OutPaths[0]]), "tools"))

		Archives = CollectAddonArchives(AddonDirectories, LooseFiles, Excludes)
		for OutPath in OutPaths:
			WriteGuiPackage(OutPath, Staged[OutPath], LooseFiles, Archives, OldPacks[OutPath])
		PublishPackages(Staged.items())

	for CliOutPath in CliOutPaths:
		print("")
		print("Packaged %s" % CliOutPath)
		print("  %-24s%10d bytes" % (CliExecutable, os.path.getsize(os.path.join(CliOutPath, CliExecutable))))

def BuildExecutables(Target, GuiPackage, CliPackage, Options):
	# Both variants share bam's build directory. Copy each build before starting the next.
	BuildArguments = ["-f", "config=release", "unit=cli,gui", "postcopy=" + GuiPackage] + Options
	Run(GetBamCommand(Target) + BuildArguments + GetBamFlags())
	for Executable in (GuiExecutable, CliExecutable):
		if not os.path.isfile(os.path.join(GuiPackage, Executable)):
			sys.exit("error: bam did not produce '%s' in '%s'" % (Executable, GuiPackage))
	shutil.move(os.path.join(GuiPackage, CliExecutable), os.path.join(CliPackage, CliExecutable))

def WriteGuiPackage(OutPath, Package, LooseFiles, Archives, OldPacks):
	print("")
	print("Packaging to %s" % OutPath)
	print("  %-24s%10d bytes" % (GuiExecutable, os.path.getsize(os.path.join(Package, GuiExecutable))))
	for Name, SourcePathname, _ in LooseFiles:
		Pathname = os.path.join(Package, Name)
		os.makedirs(os.path.dirname(Pathname), exist_ok=True)
		shutil.copyfile(SourcePathname, Pathname)
		print("  %-24s%10d bytes" % (Name, os.path.getsize(Pathname)))
	for Name, Files in Archives.items():
		PkPathname = os.path.join(Package, Name)
		os.makedirs(os.path.dirname(PkPathname), exist_ok=True)
		WritePk(PkPathname, Files)
		print("  %-24s%10d bytes  (%d files)" % (Name, os.path.getsize(PkPathname), len(Files)))
		PrintPkDiff(Name, OldPacks.get(Name), ReadPkCrcs(PkPathname))
	for Name in sorted(set(OldPacks) - set(Archives)):
		print("  %-24sremoved" % Name)

Main()
