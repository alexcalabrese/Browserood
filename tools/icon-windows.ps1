# Gives a built program its icon in Explorer: tools/icon-windows.ps1 dist/browserood.exe
# Blood can't add one itself. It puts the manifest in, and the linker takes no second resource file.
param([Parameter(Mandatory)][string]$Program)
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path $Program).Path
$ico = [IO.File]::ReadAllBytes((Join-Path $PSScriptRoot '../icons/browserood.ico'))

Add-Type -Namespace Browserood -Name Native -MemberDefinition @'
[DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
public static extern IntPtr BeginUpdateResourceW(string file, bool deleteOthers);
[DllImport("kernel32.dll", SetLastError = true)]
public static extern bool UpdateResourceW(IntPtr update, IntPtr type, IntPtr name, ushort language, byte[] data, uint size);
[DllImport("kernel32.dll", SetLastError = true)]
public static extern bool EndUpdateResourceW(IntPtr update, bool discard);
[DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
public static extern IntPtr LoadLibraryExW(string file, IntPtr reserved, uint flags);
[DllImport("kernel32.dll", SetLastError = true)]
public static extern IntPtr FindResourceW(IntPtr module, IntPtr name, IntPtr type);
[DllImport("kernel32.dll")]
public static extern bool FreeLibrary(IntPtr module);
'@
function Confirm-Call($ok, $what) {
    if (-not $ok) { throw "$what failed: error $([Runtime.InteropServices.Marshal]::GetLastWin32Error())" }
}
$icon, $group, $manifest, $english = 3, 14, 24, 1033

# In a program each picture stands alone, and the list names it by number instead of by place.
$count = [BitConverter]::ToUInt16($ico, 4)
$list = [Collections.Generic.List[byte]]::new()
$list.AddRange([byte[]]$ico[0..5])
$update = [Browserood.Native]::BeginUpdateResourceW($exe, $false)
Confirm-Call ($update -ne [IntPtr]::Zero) 'Opening the program'
for ($i = 1; $i -le $count; $i++) {
    $at = 6 + 16 * ($i - 1)
    $size = [int][BitConverter]::ToUInt32($ico, $at + 8)
    $start = [int][BitConverter]::ToUInt32($ico, $at + 12)
    $picture = [byte[]]::new($size)
    [Array]::Copy($ico, $start, $picture, 0, $size)
    Confirm-Call ([Browserood.Native]::UpdateResourceW($update, [IntPtr]$icon, [IntPtr]$i, $english, $picture, $size)) "Adding picture $i"
    $list.AddRange([byte[]]$ico[$at..($at + 11)])
    $list.AddRange([BitConverter]::GetBytes([uint16]$i))
}
Confirm-Call ([Browserood.Native]::UpdateResourceW($update, [IntPtr]$group, [IntPtr]1, $english, $list.ToArray(), $list.Count)) 'Adding the list'
Confirm-Call ([Browserood.Native]::EndUpdateResourceW($update, $false)) 'Saving the program'

# Read it back: the icon has to be there, and Blood's manifest still too.
$module = [Browserood.Native]::LoadLibraryExW($exe, [IntPtr]::Zero, 2)
Confirm-Call ($module -ne [IntPtr]::Zero) 'Reading the program back'
$found = foreach ($type in $group, $manifest) { [Browserood.Native]::FindResourceW($module, [IntPtr]1, [IntPtr]$type) -ne [IntPtr]::Zero }
[void][Browserood.Native]::FreeLibrary($module)
if ($found -contains $false) { throw "The icon or the manifest is missing from $exe" }
Write-Output "$exe has its icon"
