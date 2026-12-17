param (
    [string[]]$FilePaths
)

$TempDir = Join-Path -Path ([IO.Path]::GetTempPath()) -ChildPath ([IO.Path]::GetRandomFileName())
$counter = 0

$Exe = Join-Path $PSScriptRoot "..\out\build\x64-release\src\copy-tool-cli.exe"

if (-not (Test-Path $Exe)) {
	Write-Host "ERROR: Executable not found at $Exe. Build the project first." -ForegroundColor Red
	exit 1
}

function Invoke-CopyTestCase{
	param (
		[string]$SourceFile,
		[string]$DestinationFile
	)
	
	Write-Host "Copying file $SourceFile" -ForegroundColor Blue
	& $Exe $SourceFile $DestinationFile
	$exitCode = $LASTEXITCODE

	if ($exitCode -ne 0) {
		Write-Host "FAIL: Program exited with error code $exitCode" -ForegroundColor Red
		$script:counter++
	}	
	else {
		$SrcHash = (Get-FileHash $SourceFile).Hash
		$DstHash = (Get-FileHash $DestinationFile).Hash
		if($SrcHash -eq $DstHash){	
			Write-Host "PASS: file match"	-ForegroundColor Green
		} 
		else {
			Write-Host "FAIL: file mismatch" -ForegroundColor Red
			$script:counter+=1
		}
	}
}

try{
	New-Item -Path $TempDir -ItemType Directory -Force | Out-Null
	Write-Output "Created temp directory: $TempDir"

	$TestCases = @(
		@{ Name = "large"; Size = 700000000}
		@{ Name = "empty"; Size = 0}
		@{ Name = "normal"; Size = 7000000}
		@{ Name = "small"; Size = 1000}
		@{ Name = "small2"; Size = 1}
		@{ Name = "small3"; Size = 32767}
		@{ Name = "small4"; Size = 32768}
		@{ Name = "small5"; Size = 32769}
		@{ Name = "small6"; Size = 131073}
	)
	
	$Rng = [System.Random]::new()

	foreach ($Case in $TestCases) {
		$SourceFile = Join-Path -Path $TempDir -ChildPath "$($Case.Name).bin"
		$DestinationFile = Join-Path -Path $TempDir -ChildPath "$($Case.Name)-copy.bin"

		$ByteArray = [byte[]]::new($Case.Size)	
		if($Case.Size -gt 0) {
			$Rng.NextBytes($ByteArray)
		}
		[System.IO.File]::WriteAllBytes($SourceFile, $ByteArray)
	
		$ByteArray = $null
		Invoke-CopyTestCase $SourceFile $DestinationFile
	}

	foreach($SourceFile in $FilePaths) {
		if (Test-Path -Path $SourceFile) {
			$fileName = Split-Path -Path $SourceFile -Leaf
			$DestinationFile = Join-Path -Path $TempDir -ChildPath "$($fileName)-copy.bin"
			Invoke-CopyTestCase $SourceFile $DestinationFile
		} 
		else {
			Write-Host "Error: $SourceFile is invalid path." -ForegroundColor Red
			$script:counter++
		}
	}
}
finally{
	if (Test-Path -Path $TempDir) {
		Remove-Item -Path $TempDir -Recurse -Force
		Write-Output "Cleaned up temp directory"
	}
}

if ($counter -gt 0) { exit 1 }
exit 0
