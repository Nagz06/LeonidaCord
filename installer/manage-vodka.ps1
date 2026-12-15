param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('Check', 'Apply', 'Remove', 'Inspect', 'Repair')]
    [string]$Action,
    [Parameter(Mandatory = $true)]
    [string]$AppDirectory,
    [string]$VodkaDirectory
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$script:PayloadDirectory = $PSScriptRoot

function Read-Bytes([string]$Path) {
    try { $attributes = [IO.File]::GetAttributes($Path) }
    catch [IO.FileNotFoundException], [IO.DirectoryNotFoundException] { return $null }
    if ($attributes -band ([IO.FileAttributes]::Directory -bor [IO.FileAttributes]::ReparsePoint)) {
        throw "Expected an ordinary file at $Path."
    }
    return ,([IO.File]::ReadAllBytes($Path))
}

function Same-Bytes([byte[]]$A, [byte[]]$B) {
    if ($null -eq $A -or $null -eq $B) { return ($null -eq $A -and $null -eq $B) }
    return [Convert]::ToBase64String($A) -ceq [Convert]::ToBase64String($B)
}

function Hash-Bytes([byte[]]$Bytes) {
    if ($null -eq $Bytes) { return '' }
    $sha = [Security.Cryptography.SHA256]::Create()
    try { return [Convert]::ToBase64String($sha.ComputeHash($Bytes)) }
    finally { $sha.Dispose() }
}

function Full-Folder([string]$Path) {
    $full = [IO.Path]::GetFullPath($Path)
    if ($full.Length -gt [IO.Path]::GetPathRoot($full).Length) { $full = $full.TrimEnd('\', '/') }
    return $full
}

function Owned-Edit([string]$Path, [byte[]]$Payload, [string]$OwnedHash) {
    $before = Read-Bytes $Path
    if ($null -ne $before -and (Hash-Bytes $before) -cne $OwnedHash -and
        -not (Same-Bytes $before $Payload)) {
        throw "Kept a conflicting file at $Path. Move it before continuing."
    }
    return @{ Path = $Path; Before = $before; After = $Payload; Hash = (Hash-Bytes $Payload) }
}

function Mod-Edit([string]$Path, [byte[]]$Payload, [string]$OwnedHash) {
    $parent = [IO.Path]::GetDirectoryName($Path)
    if ([IO.Directory]::Exists($parent) -and
        ([IO.File]::GetAttributes($parent) -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Expected an ordinary mod directory at $parent."
    }
    $edit = Owned-Edit $Path $Payload $OwnedHash
    $edit.CreateParent = $null -ne $Payload -and -not [IO.Directory]::Exists($parent)
    return $edit
}

function Settings-Edit([string]$Directory) {
    $path = Join-Path $Directory 'leonidacord.ini'
    $before = Read-Bytes $path
    $templatePath = Join-Path $PSScriptRoot 'leonidacord.example.ini'
    if ($null -eq $before) { return @{ Path = $path; Before = $null; After = [IO.File]::ReadAllBytes($templatePath) } }
    $encoding = [Text.Encoding]::Default
    $text = $encoding.GetString($before)
    $template = [IO.File]::ReadAllText($templatePath)
    $keys = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    foreach ($line in ($text -split "`r`n|`n|`r")) {
        if ($line -match '^[ \t]*([;#][ \t]*)?([a-z][a-z0-9_]*)[ \t]*=') { $null = $keys.Add($Matches[2]) }
    }
    $append = [Collections.Generic.List[string]]::new()
    foreach ($line in ($template -split "`r`n|`n|`r")) {
        if ($line -match '^[ \t]*([;#][ \t]*)?([a-z][a-z0-9_]*)[ \t]*=') {
            if (-not $keys.Add($Matches[2])) { continue }
        }
        $append.Add($line)
    }
    $afterText = $text.TrimEnd("`r", "`n") + "`r`n`r`n; LeonidaCord settings added by Setup`r`n" + ($append -join "`r`n") + "`r`n"
    return @{ Path = $path; Before = $before; After = $encoding.GetBytes($afterText) }
}

function Remove-EmptyDirectory([string]$Path) {
    try {
        if ([IO.Directory]::Exists($Path) -and
            -not ([IO.File]::GetAttributes($Path) -band [IO.FileAttributes]::ReparsePoint)) {
            [IO.Directory]::Delete($Path, $false)
        }
    } catch [IO.IOException], [UnauthorizedAccessException] { }
}

function Get-VodkaPlan([string]$Target) {
    $statePath = Join-Path $AppDirectory 'vodka-install.json'
    $stateBytes = Read-Bytes $statePath
    $old = @{ Folder = ''; ModHash = ''; ConfigHash = ''; PluginHash = ''; DoctorHash = ''; ModsDirectoryCreated = $false; PluginDirectoryCreated = $false; DoctorDirectoryCreated = $false }
    if ($null -ne $stateBytes) {
        $stored = [Text.Encoding]::UTF8.GetString($stateBytes) | ConvertFrom-Json
        foreach ($key in 'Folder', 'ModHash', 'ConfigHash') {
            if ($stored.$key -isnot [string]) { throw 'Saved Vodka installation data is not valid.' }
            $old[$key] = $stored.$key
        }
        foreach ($key in 'PluginHash', 'DoctorHash') {
            if ($null -ne $stored.PSObject.Properties[$key]) { $old[$key] = [string]$stored.$key }
        }
        foreach ($key in 'ModsDirectoryCreated', 'PluginDirectoryCreated', 'DoctorDirectoryCreated') {
            if ($null -ne $stored.PSObject.Properties[$key]) { $old[$key] = $stored.$key -eq $true }
        }
    }
    if ($Target) {
        foreach ($file in 'vodka.exe', 'vodka-launcher.exe') {
            if (-not [IO.File]::Exists((Join-Path $Target $file))) { throw "Select the Vodka folder containing $file." }
        }
    }
    $edits = [Collections.Generic.List[object]]::new()
    $dirs = [Collections.Generic.List[string]]::new()
    if ($Target) {
        $modPayload = Read-Bytes (Join-Path $script:PayloadDirectory 'LeonidaCordVodka.dll')
        $pluginPayload = Read-Bytes (Join-Path $script:PayloadDirectory 'LeonidaCordVise.asi')
        $doctorPayload = Read-Bytes (Join-Path $script:PayloadDirectory 'leonidacord-doctor.exe')
        if ($null -eq $modPayload -or $null -eq $pluginPayload -or $null -eq $doctorPayload) {
            throw 'The complete Vodka setup payload is missing one or more files.'
        }
        $companion = Join-Path (Full-Folder $AppDirectory) 'LeonidaCord.exe'
        $encoding = [Text.Encoding]::Unicode
        $configPayload = [byte[]]($encoding.GetPreamble() + $encoding.GetBytes("[LeonidaCord]`r`nCompanion=$companion`r`n"))
        $same = $Target -ieq $old.Folder
        if ($old.Folder -and -not $same) {
            foreach ($entry in @(
                @{Path=(Join-Path $old.Folder 'mods\LeonidaCordVodka.dll'); Hash=$old.ModHash},
                @{Path=(Join-Path $old.Folder 'mods\LeonidaCordVodka.dll.disabled'); Hash=$old.ModHash},
                @{Path=(Join-Path $old.Folder 'mods\LeonidaCordVodka.dll.off'); Hash=$old.ModHash},
                @{Path=(Join-Path $old.Folder 'mods\LeonidaCordVodka.ini'); Hash=$old.ConfigHash},
                @{Path=(Join-Path $old.Folder 'plugins\LeonidaCordVise.asi'); Hash=$old.PluginHash},
                @{Path=(Join-Path $old.Folder 'bin\leonidacord-doctor.exe'); Hash=$old.DoctorHash}
            )) {
                $bytes = Read-Bytes $entry.Path
                if ($null -ne $bytes -and $entry.Hash -and (Hash-Bytes $bytes) -ceq $entry.Hash) {
                    $edits.Add(@{Path=$entry.Path; Before=$bytes; After=$null})
                }
            }
            if ($old.ModsDirectoryCreated) { $dirs.Add((Join-Path $old.Folder 'mods')) }
            if ($old.PluginDirectoryCreated) { $dirs.Add((Join-Path $old.Folder 'plugins')) }
            if ($old.DoctorDirectoryCreated) { $dirs.Add((Join-Path $old.Folder 'bin')) }
        }
        $modPath = Join-Path $Target 'mods\LeonidaCordVodka.dll'
        $modCopies = @(
            foreach ($suffix in '', '.disabled', '.off') {
                $candidate = $modPath + $suffix
                if ($null -ne (Read-Bytes $candidate)) { $candidate }
            }
        )
        if ($modCopies.Count -gt 1) { throw 'Multiple LeonidaCord Vodka mods were found. Keep one copy.' }
        if ($modCopies.Count -eq 1) { $modPath = $modCopies[0] }
        $modEdit = Mod-Edit $modPath $modPayload $(if ($same) { $old.ModHash } else { '' })
        $configEdit = Mod-Edit (Join-Path $Target 'mods\LeonidaCordVodka.ini') $configPayload $(if ($same) { $old.ConfigHash } else { '' })
        $pluginEdit = Mod-Edit (Join-Path $Target 'plugins\LeonidaCordVise.asi') $pluginPayload $(if ($same) { $old.PluginHash } else { '' })
        $doctorEdit = Mod-Edit (Join-Path $Target 'bin\leonidacord-doctor.exe') $doctorPayload $(if ($same) { $old.DoctorHash } else { '' })
        $edits.Add($modEdit); $edits.Add($configEdit); $edits.Add($pluginEdit); $edits.Add($doctorEdit)
        $settings = Settings-Edit $Target
        if (-not (Same-Bytes $settings.Before $settings.After)) { $edits.Add($settings) }
        $new = [Text.Encoding]::UTF8.GetBytes((@{
            Folder=$Target; ModHash=$modEdit.Hash; ConfigHash=$configEdit.Hash; PluginHash=$pluginEdit.Hash; DoctorHash=$doctorEdit.Hash
            ModsDirectoryCreated=($modEdit.CreateParent -or ($same -and $old.ModsDirectoryCreated))
            PluginDirectoryCreated=($pluginEdit.CreateParent -or ($same -and $old.PluginDirectoryCreated))
            DoctorDirectoryCreated=($doctorEdit.CreateParent -or ($same -and $old.DoctorDirectoryCreated))
        } | ConvertTo-Json -Compress))
        $edits.Add(@{ Path=$statePath; Before=$stateBytes; After=$new })
    } else {
        if ($old.Folder) {
            foreach ($entry in @(
                @{Path=(Join-Path $old.Folder 'mods\LeonidaCordVodka.dll'); Hash=$old.ModHash},
                @{Path=(Join-Path $old.Folder 'mods\LeonidaCordVodka.dll.disabled'); Hash=$old.ModHash},
                @{Path=(Join-Path $old.Folder 'mods\LeonidaCordVodka.dll.off'); Hash=$old.ModHash},
                @{Path=(Join-Path $old.Folder 'mods\LeonidaCordVodka.ini'); Hash=$old.ConfigHash},
                @{Path=(Join-Path $old.Folder 'plugins\LeonidaCordVise.asi'); Hash=$old.PluginHash},
                @{Path=(Join-Path $old.Folder 'bin\leonidacord-doctor.exe'); Hash=$old.DoctorHash}
            )) {
                $bytes = Read-Bytes $entry.Path
                if ($null -ne $bytes -and (Hash-Bytes $bytes) -ceq $entry.Hash) { $edits.Add(@{Path=$entry.Path; Before=$bytes; After=$null}) }
            }
            if ($old.ModsDirectoryCreated) { $dirs.Add((Join-Path $old.Folder 'mods')) }
            if ($old.PluginDirectoryCreated) { $dirs.Add((Join-Path $old.Folder 'plugins')) }
            if ($old.DoctorDirectoryCreated) { $dirs.Add((Join-Path $old.Folder 'bin')) }
        }
        $edits.Add(@{Path=$statePath; Before=$stateBytes; After=$null})
    }
    return @{ Edits=$edits; Directories=$dirs; OldFolder=$old.Folder }
}

function Invoke-Edits($Plan, [bool]$CheckOnly) {
    foreach ($edit in $Plan.Edits) {
        if (Same-Bytes $edit.Before $edit.After) { continue }
        $parent = [IO.Path]::GetDirectoryName($edit.Path)
        if ($CheckOnly) { continue }
        if (-not [IO.Directory]::Exists($parent)) { $null = [IO.Directory]::CreateDirectory($parent) }
        if (-not (Same-Bytes (Read-Bytes $edit.Path) $edit.Before)) { throw "File changed during setup: $($edit.Path)" }
        $stage = Join-Path $parent ('.leonidacord-' + [Guid]::NewGuid().ToString('N') + '.tmp')
        try {
            if ($null -eq $edit.After) { [IO.File]::Delete($edit.Path) }
            else {
                [IO.File]::WriteAllBytes($stage, $edit.After)
                if ([IO.File]::Exists($edit.Path)) { [IO.File]::Replace($stage, $edit.Path, $null) }
                else { [IO.File]::Move($stage, $edit.Path) }
            }
        } finally { Remove-Item -LiteralPath $stage -Force -ErrorAction SilentlyContinue }
    }
}

try {
    $statePath = Join-Path $AppDirectory 'vodka-install.json'
    $oldState = Read-Bytes $statePath
    $oldFolder = if ($oldState) { [string](([Text.Encoding]::UTF8.GetString($oldState) | ConvertFrom-Json).Folder) } else { '' }
    if ($Action -eq 'Inspect') {
        if (-not $oldFolder) { throw 'No Vodka integration is recorded. Run setup for your Vodka folder.' }
        foreach ($file in 'vodka.exe', 'vodka-launcher.exe') {
            if (-not [IO.File]::Exists((Join-Path $oldFolder $file))) { throw "The saved Vodka folder is missing $file." }
        }
        Write-Output 'Vodka installation record and launcher files are present.'
        exit 0
    }
    if ($Action -eq 'Repair') {
        if (-not $oldFolder) { throw 'No Vodka folder is recorded. Run setup and select your Vodka installation.' }
        if (Get-Process -Name 'vodka', 'vodka-launcher', 'game_scarlett_master', 'LeonidaCord' -ErrorAction SilentlyContinue) {
            throw 'Close Vodka and GTA VI before repairing.'
        }
        $script:PayloadDirectory = Join-Path $AppDirectory 'repair'
        $backup = Read-Bytes (Join-Path $script:PayloadDirectory 'LeonidaCord.exe')
        $installed = Read-Bytes (Join-Path $AppDirectory 'LeonidaCord.exe')
        if ($backup -and -not (Same-Bytes $backup $installed)) { [IO.File]::WriteAllBytes((Join-Path $AppDirectory 'LeonidaCord.exe'), $backup) }
        $VodkaDirectory = $oldFolder
    }
    if ($Action -in 'Check', 'Apply' -and (-not $VodkaDirectory -or -not [IO.Directory]::Exists($VodkaDirectory))) {
        throw 'Select the Vodka folder containing vodka.exe and vodka-launcher.exe.'
    }
    $target = if ($Action -in 'Check', 'Apply') { Full-Folder $VodkaDirectory } else { '' }
    $plan = Get-VodkaPlan $target
    Invoke-Edits $plan ($Action -eq 'Check')
    if ($Action -ne 'Check') { foreach ($dir in $plan.Directories) { Remove-EmptyDirectory $dir } }
    exit 0
} catch {
    [Console]::Error.WriteLine($_.Exception.Message -replace '\r?\n', ' ')
    exit 1
}
