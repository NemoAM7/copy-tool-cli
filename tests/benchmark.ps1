param (
        [int]$Size = 700000000,
        [int]$Count = 1  
)


$TempDir = Join-Path -Path ([IO.Path]::GetTempPath()) -ChildPath ([IO.Path]::GetRandomFileName())
$counter = 0

$Exe = Join-Path $PSScriptRoot "..\out\build\x64-release\src\copy-tool-cli.exe"

if (-not (Test-Path $Exe)) {
	Write-Host "ERROR: Executable not found at $Exe. Build the project first." -ForegroundColor Red
	exit 1
}

function Invoke-BenchmarkTestcase{
	param (
		[string]$SourceFile,
		[string]$DestinationFile
	)


	Write-Host "Benchmarking $SourceFile" -ForegroundColor Blue
	& $Exe -b $SourceFile $DestinationFile
	$exitCode = $LASTEXITCODE

	if ($exitCode -ne 0) {
		Write-Host "FAIL: Program exited with error code $exitCode" -ForegroundColor Red
		$script:counter++
	}
}

function Write-PopulateFile {
	param (
		[string]$SourceFile,
		[int]$Size
	)

	$buffer = New-Object byte[] 65536	
	
	$rng = [System.Security.Cryptography.RandomNumberGenerator]::Create()
	$stream = [System.IO.File]::OpenWrite($SourceFile)
	try{
		$written = 0
		while ($written -lt $Size) {
			$toWrite = [Math]::Min($buffer.Length, $Size - $written)
			$rng.GetBytes($buffer, 0, $toWrite)
			$stream.Write($buffer, 0, $toWrite)
			$written += $toWrite	
		}
	} finally {
		$stream.Close()
		$rng.Dispose()
	}
}

try{
	New-Item -Path $TempDir -ItemType Directory -Force | Out-Null
	Write-Output "Created temp directory: $TempDir"

	$SrcName = [IO.Path]::GetRandomFileName()
	$SourceFile = Join-Path -Path $TempDir -ChildPath "$SrcName.bin"

	Write-PopulateFile $SourceFile $Size

	for ($i = 1; $i -le $Count; $i++) {
		$DstName = [IO.Path]::GetRandomFileName()

		$DestinationFile = Join-Path -Path $TempDir -ChildPath "$DstName-copy-$i.bin"	
	
		Invoke-BenchmarkTestcase $SourceFile $DestinationFile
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
