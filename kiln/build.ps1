param([string]$Kiln = "C:\Program Files (x86)\Steam\steamapps\common\Enshrouded\kiln")
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot
$version = (Get-Content "$root/mod.json" -Raw | ConvertFrom-Json).version
$out = "$root/build/kiln-controls"
New-Item $out -ItemType Directory -Force | Out-Null
$runtime = (Get-ChildItem "$Kiln/dotnet/shared/Microsoft.NETCore.App/10.*" -Directory | Sort-Object { [version]$_.Name } | Select-Object -Last 1).FullName
if (!$runtime) { throw "Kiln .NET 10 runtime not found" }
$compiler = (Get-ChildItem "$env:ProgramFiles/dotnet/sdk/*/Roslyn/bincore/csc.dll" | Sort-Object FullName | Select-Object -Last 1).FullName
$refs = foreach ($name in 'System.Private.CoreLib','System.Runtime','System.Collections','System.IO.MemoryMappedFiles','System.Text.RegularExpressions','System.ComponentModel.Primitives','System.Runtime.InteropServices') { "/r:$runtime/$name.dll" }
$refs += foreach ($name in 'Api','Client','Ui') { "/r:$Kiln/host/Kiln.$name.dll" }
dotnet $compiler /nologo /nostdlib /target:library /nullable:enable /optimize /deterministic @refs "/out:$out/WorstMapControls.dll" "$PSScriptRoot/MapControls.cs"
if ($LASTEXITCODE) { throw "Kiln controls compile failed" }
$manifest = Get-Content "$PSScriptRoot/kiln.mod.json" -Raw | ConvertFrom-Json
$manifest | Add-Member -NotePropertyName version -NotePropertyValue $version
$manifest | ConvertTo-Json | Set-Content "$out/kiln.mod.json" -Encoding ascii
if (Test-Path "$out/previews") { Remove-Item "$out/previews" -Recurse }
Copy-Item "$PSScriptRoot/previews" -Destination $out -Recurse
# Package the Nexus preview unchanged in aspect ratio inside Kiln's square slot.
Add-Type -AssemblyName System.Drawing
$preview = [System.Drawing.Image]::FromFile("$root/dist/nexus/images/00-preview-16x9.jpg")
$icon = [System.Drawing.Bitmap]::new(256,256)
$graphics = [System.Drawing.Graphics]::FromImage($icon)
try {
    $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $height = [int](256 * $preview.Height / $preview.Width)
    $graphics.DrawImage($preview,0,[int]((256-$height)/2),256,$height)
    $icon.Save("$out/mod-icon.png",[System.Drawing.Imaging.ImageFormat]::Png)
} finally {
    $graphics.Dispose()
    $icon.Dispose()
    $preview.Dispose()
}
# Windows PowerShell writes folder entries with backslashes, so zip with Python.
python -c "import sys,pathlib as p,zipfile as z; r=p.Path(sys.argv[1]); o=z.ZipFile(sys.argv[2],'w',z.ZIP_DEFLATED); [o.write(f,f.relative_to(r).as_posix()) for f in [r/'mod-icon.png',r/'kiln.mod.json',r/'WorstMapControls.dll',*sorted((r/'previews').glob('*.png'))]]; o.close()" $out "$root/dist/Worst-Map-Kiln-Controls-$version.zip"
if ($LASTEXITCODE) { throw "Controls ZIP failed" }

