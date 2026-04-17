$dllPath = "Build\Cheat\CLINE_Cheat_x64.dll"
$outputPath = "Loader\DllData.h"

if (Test-Path $dllPath) {
    Write-Host "Reading DLL..."
    $bytes = [System.IO.File]::ReadAllBytes($dllPath)
    Write-Host "DLL size: $($bytes.Length) bytes"
    
    Write-Host "Generating header..."
    $sb = [System.Text.StringBuilder]::new()
    [void]$sb.AppendLine("// Auto-generated DLL data")
    [void]$sb.AppendLine("// Size: $($bytes.Length) bytes")
    [void]$sb.AppendLine("unsigned char DllData[$($bytes.Length)] = {")
    
    for ($i = 0; $i -lt $bytes.Length; $i += 16) {
        $line = "    "
        $end = [Math]::Min($i + 16, $bytes.Length)
        for ($j = $i; $j -lt $end; $j++) {
            $line += "0x{0:X2}" -f $bytes[$j]
            if ($j -lt $bytes.Length - 1) { $line += ", " }
        }
        [void]$sb.AppendLine($line)
    }
    
    [void]$sb.AppendLine("};")
    
    Write-Host "Writing file..."
    [System.IO.File]::WriteAllText($outputPath, $sb.ToString())
    Write-Host "Done! DllData.h generated."
} else {
    Write-Host "DLL not found: $dllPath"
}
