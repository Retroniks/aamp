-- This is totally a hack
function BatchCFiles(input, output, batch_size)
	if true then
		return input
	end

	if batch_size <= 1 then
		return input
	end

	local batch_index = 0
	local batch_files = NewTable()	
	local path = ModulePath()
	
	batch_exception = ""

	os.execute("mkdir .bam > nul 2>&1")

	while #input > 0 do
		local batch = ""
		local old_batch = ""
		local files_in_batch = 0
		local batch_file

		-- No internet connection, so whats a better way of doing this?
		if batch_index < 10 then
			batch_file = ".bam/" .. path .. output .. "0" .. batch_index .. ".cpp"
		else
			batch_file = ".bam/" .. path .. output .. batch_index .. ".cpp"
		end
	
		while files_in_batch < batch_size and #input > 0 do
			if string.find(batch_exception, PathFilename(input[1])) == nil then
				batch = batch .. "#include <" .. input[1] .. ">\n"
				files_in_batch = files_in_batch + 1
			else
				table.insert(batch_files, input[1])
			end
			table.remove(input, 1)
		end

		local file = io.open(batch_file, "r")
		if file then
			file:close()
			for line in io.lines(batch_file) do
				old_batch = old_batch .. line .. "\n"
			end
		end	

		if batch ~= old_batch then
			local file = io.open(batch_file, "w")
			file:write(batch)
			file:close()
		end
		
		batch_index = batch_index + 1
		table.insert(batch_files, batch_file)
	end

	return batch_files
end
