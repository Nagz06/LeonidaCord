param(
    [string]$LarpDirectory = $env:LEONIDACORD_DOCTOR_LARP,
    [string]$AppDirectory
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

Remove-Item Env:LEONIDACORD_DOCTOR_SCRIPT, Env:LEONIDACORD_DOCTOR_LARP -ErrorAction SilentlyContinue

$uninstallKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{703ECB6E-E526-4AE2-A86F-69609C146E65}_is1'
$install = Get-Item -LiteralPath $uninstallKey -ErrorAction SilentlyContinue
$version = 'unknown'
if ($null -ne $install) {
    if (-not $AppDirectory) { $AppDirectory = [string]$install.GetValue('Inno Setup: App Path') }
    if (-not $AppDirectory) { $AppDirectory = [string]$install.GetValue('InstallLocation') }
    $displayVersion = [string]$install.GetValue('DisplayVersion')
    if ($displayVersion -match '^\d{1,5}(\.\d{1,5}){1,3}$') { $version = $displayVersion }
}
if (-not $AppDirectory) { $AppDirectory = Join-Path $env:LOCALAPPDATA 'Programs\LeonidaCord' }
$integrationTool = Join-Path $AppDirectory 'manage-hook.ps1'
$testTool = Join-Path $AppDirectory 'LeonidaCordPresence.exe'
$issueUrl = 'https://github.com/itzdaimy/LeonidaCord/issues/new/choose'
$discordTest = 'Not run.'

function Check([string]$Status, [string]$Name, [string]$Detail) {
    [pscustomobject]@{ Status = $Status; Name = $Name; Detail = $Detail }
}

function Get-Settings {
    $result = @{ Image = 'cover'; Text = 'off'; Issue = '' }
    $path = Join-Path $LarpDirectory 'leonidacord.ini'
    if (-not [IO.File]::Exists($path)) {
        $result.Issue = 'leonidacord.ini is missing. Run Repair to create it with defaults.'
        return $result
    }
    try {
        $content = [Text.Encoding]::UTF8.GetString([IO.File]::ReadAllBytes($path))
        if ($content.Contains([char]0)) { throw 'Unsupported encoding.' }
        foreach ($line in ($content -split "`n")) {
            if ($line.TrimStart([char]0xFEFF) -cmatch '^\s*(image|text)\s*=\s*([^;#]*)') {
                $result[$Matches[1]] = $Matches[2].Trim(' ', "`t", "`r")
            }
        }
    } catch {
        $result.Issue = 'Could not read leonidacord.ini. Check that it is a UTF-8 text file.'
    }
    return $result
}

function Test-DiscordPipe {
    for ($index = 0; $index -lt 10; $index++) {
        $pipe = [IO.Pipes.NamedPipeClientStream]::new('.', "discord-ipc-$index", 'InOut')
        try {
            $pipe.Connect(50)
            return $true
        } catch [TimeoutException], [IO.IOException], [UnauthorizedAccessException] {
        } finally {
            $pipe.Dispose()
        }
    }
    return $false
}

function Get-RecentEvents {
    $log = Join-Path $AppDirectory 'LeonidaCord.log'
    if (-not [IO.File]::Exists($log)) { return }
    foreach ($line in (Get-Content -LiteralPath $log -Tail 100 -ErrorAction SilentlyContinue)) {
        if ($line -notmatch '^([0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z) (.*)$') { continue }
        $time = $Matches[1]
        $event = switch -Regex ($Matches[2]) {
            '^Attached to runner PID ' { 'Attached to Larp.' }
            '^Matching Larp runner did not start|^Invalid launcher process identity|^The original Larp launcher process is unavailable|^Configured Larp executable is unavailable' { 'Could not attach to Larp.' }
            '^Discord acknowledged Rich Presence\.$' { 'Discord acknowledged Rich Presence.' }
            '^Discord RPC unavailable\.' { 'Discord RPC unavailable.' }
            '^Runner session ended\.' { 'Runner session ended.' }
        }
        if ($event) { [pscustomobject]@{ Time = $time; Event = $event } }
    }
}

function Get-FileDigest([string]$Path) {
    $stream = [IO.File]::OpenRead($Path)
    try {
        $sha = [Security.Cryptography.SHA256]::Create()
        try { [Convert]::ToBase64String($sha.ComputeHash($stream)) }
        finally { $sha.Dispose() }
    } finally { $stream.Dispose() }
}

function Get-Checks($Settings, $Events) {
    try {
        if (-not [IO.File]::Exists($integrationTool)) { throw 'Missing integration tool.' }
        & $integrationTool Inspect $AppDirectory $LarpDirectory
    } catch {
        Check FAIL 'Setup files' 'The installed integration tool could not run. Run LeonidaCord Setup again.'
    }

    $statePath = Join-Path $AppDirectory 'larp-install.json'
    try {
        $state = [IO.File]::ReadAllText($statePath) | ConvertFrom-Json
        if ($state.Folder -ieq $LarpDirectory) {
            Check PASS 'Installed folder' 'Setup points to this Larp folder.'
        } else {
            Check FAIL 'Installed folder' 'Setup points to another Larp folder. Run setup to switch folders.'
        }
    } catch {
        Check WARN 'Installed folder' 'Setup has no readable folder record. Try Repair, or run setup again if it fails.'
    }

    $companion = Join-Path $AppDirectory 'LeonidaCord.exe'
    $repairCopy = Join-Path $AppDirectory 'repair\LeonidaCord.exe'
    try {
        if (-not [IO.File]::Exists($companion)) {
            Check FAIL 'Companion' 'LeonidaCord.exe is missing. Run Repair.'
        } elseif ([IO.File]::Exists($repairCopy) -and
            (Get-FileDigest $companion) -cne (Get-FileDigest $repairCopy)) {
            Check FAIL 'Companion' 'LeonidaCord.exe differs from its setup copy. Run Repair.'
        } else {
            Check PASS 'Companion' 'LeonidaCord.exe is present.'
        }
    } catch {
        Check WARN 'Companion' 'Could not verify LeonidaCord.exe. Close the game and check again.'
    }

    $imageValid = $Settings.Image -cin 'cover', 'cover2'
    $textValid = $Settings.Text -cin 'on', 'off'
    if ($Settings.Issue) {
        Check WARN 'Settings' $Settings.Issue
    } elseif (-not ($imageValid -and $textValid)) {
        Check WARN 'Settings' 'Use image = cover or cover2 and text = on or off in leonidacord.ini.'
    } else {
        Check PASS 'Settings' ("image = {0}, text = {1}" -f $Settings.Image, $Settings.Text)
    }

    $plugin = [IO.File]::Exists((Join-Path $LarpDirectory 'bin\plugins\LeonidaCordVise.asi'))
    $core = [IO.File]::Exists((Join-Path $LarpDirectory 'bin\vise_core.dll')) -and
        [IO.File]::Exists((Join-Path $LarpDirectory 'bin\xinput1_4.dll'))
    if ($Settings.Text -ceq 'on' -and (-not $core -or -not $plugin)) {
        if (-not $core) { Check WARN 'VISE' 'Gameplay text is on. Install VISE in this Larp folder.' }
        if (-not $plugin) { Check WARN 'Gameplay add-on' 'LeonidaCordVise.asi is missing. Try Repair or use bundled setup.' }
    } elseif ($Settings.Text -ceq 'on') {
        Check PASS 'VISE files' 'The VISE core, proxy and gameplay add-on are present. Verify gameplay text in a game session.'
    } elseif (-not $plugin -and [IO.File]::Exists((Join-Path $AppDirectory 'repair\LeonidaCordVise.asi'))) {
        Check WARN 'Gameplay add-on' 'Bundled setup provides the missing add-on. Run Repair to restore it.'
    } else {
        Check INFO 'Gameplay text' 'Optional gameplay text is off.'
    }

    if (Test-DiscordPipe) {
        Check PASS 'Discord connection' 'The local Discord desktop connection is reachable.'
    } else {
        Check WARN 'Discord connection' 'Open the Discord desktop app and run checks again.'
    }

    $lastActivity = ''
    foreach ($item in $Events) {
        switch ($item.Event) {
            'Attached to Larp.' { $lastActivity = '' }
            'Could not attach to Larp.' { $lastActivity = $item.Event }
            'Discord acknowledged Rich Presence.' { $lastActivity = $item.Event }
            'Discord RPC unavailable.' { $lastActivity = $item.Event }
        }
    }
    switch ($lastActivity) {
        'Discord acknowledged Rich Presence.' { Check PASS 'Recent session' $lastActivity }
        'Discord RPC unavailable.' { Check WARN 'Recent session' 'Discord RPC was unavailable. Run the Discord test.' }
        'Could not attach to Larp.' { Check WARN 'Recent session' 'The companion could not attach. Launch Larp using series-x.cmd or series-s.cmd.' }
        default { Check INFO 'Recent session' 'No recent Discord result. Start Larp normally to record one.' }
    }
}

function Invoke-DiscordTest {
    if (-not [IO.File]::Exists($testTool)) {
        Write-Host 'The Discord test tool is missing. Run LeonidaCord Setup again.'
        return 'Test tool missing.'
    }
    $created = $false
    $guard = [Threading.Mutex]::new($false, 'Local\LeonidaCord-1580938487501168728', [ref]$created)
    try {
        if (-not $created -or (Get-Process -Name 'larp' -ErrorAction SilentlyContinue)) {
            Write-Host 'Close the game and wait for LeonidaCord to exit before testing Discord.'
            return 'Skipped while Larp or the companion was active.'
        }
        $settings = Get-Settings
        $image = if ($settings.Image -ceq 'cover2') { 'cover2' } else { 'cover' }
        Write-Host 'Publishing a test card for 8 seconds. Check your Discord profile.'
        & $testTool 1580938487501168728 $image 8 | Out-Host
        if ($LASTEXITCODE -eq 0) { return 'Discord acknowledged the test card.' }
        return 'The test card was not acknowledged.'
    } finally {
        $guard.Dispose()
    }
}

function New-Report($Checks, $Events) {
    Add-Type -AssemblyName System.IO.Compression
    $suffix = [Guid]::NewGuid().ToString('N').Substring(0, 8)
    $fileName = 'LeonidaCord-Report-{0}-{1}.zip' -f [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss'), $suffix
    $path = Join-Path ([IO.Path]::GetTempPath()) $fileName
    $stream = [IO.File]::Open($path, 'CreateNew', 'ReadWrite', 'None')
    try {
        $archive = [IO.Compression.ZipArchive]::new($stream, 'Create')
        try {
            $entry = $archive.CreateEntry('diagnostics.txt')
            $writer = [IO.StreamWriter]::new($entry.Open())
            try {
                $writer.WriteLine('LeonidaCord Doctor report')
                $writer.WriteLine('Created (UTC): ' + [DateTime]::UtcNow.ToString('o'))
                $writer.WriteLine('LeonidaCord version: ' + $version)
                $writer.WriteLine('Discord test: ' + $discordTest)
                $writer.WriteLine()
                foreach ($item in $Checks) { $writer.WriteLine((Format-Check $item)) }
                $writer.WriteLine()
                $writer.WriteLine('Recent companion events reported by this Windows installation:')
                foreach ($item in ($Events | Select-Object -Last 20)) {
                    $writer.WriteLine($item.Time + ' ' + $item.Event)
                }
                $writer.WriteLine()
                $writer.WriteLine('Describe what happened and attach this ZIP when filing an issue:')
                $writer.WriteLine($issueUrl)
            } finally { $writer.Dispose() }
        } finally { $archive.Dispose() }
    } catch {
        $stream.Dispose()
        [IO.File]::Delete($path)
        throw
    } finally { $stream.Dispose() }
    return $path
}

function Format-Check($Item) {
    '[{0}] {1} - {2}' -f $Item.Status, $Item.Name, $Item.Detail
}

function Show-Checks {
    $events = @(Get-RecentEvents)
    foreach ($item in (Get-Checks (Get-Settings) $events)) {
        Write-Host (Format-Check $item)
    }
}

Write-Host 'LeonidaCord Doctor'
Write-Host "Larp folder: $LarpDirectory`n"
try { Show-Checks } catch { Write-Host $_.Exception.Message }
while ($true) {
    Write-Host "`n[1] Run checks   [2] Test Discord   [3] Repair   [4] Create report ZIP   [Q] Quit"
    Write-Host 'Choose an option: ' -NoNewline
    $choice = [Console]::ReadLine()
    if ($null -eq $choice -or $choice.Trim() -ieq 'q') { break }
    try {
        switch ($choice.Trim()) {
            '1' { Show-Checks }
            '2' { $discordTest = Invoke-DiscordTest }
            '3' {
                if (-not [IO.File]::Exists($integrationTool)) { throw 'Run LeonidaCord Setup to restore the missing repair tool.' }
                & $integrationTool Repair $AppDirectory $LarpDirectory
                if ($LASTEXITCODE -ne 0) { throw 'Repair stopped. Review the error above and try again.' }
                Write-Host "Repair finished. Running checks again.`n"
                Show-Checks
            }
            '4' {
                $events = @(Get-RecentEvents)
                $checks = @(Get-Checks (Get-Settings) $events)
                $path = New-Report $checks $events
                Write-Host "Report ZIP saved to $path"
                Write-Host "Open $issueUrl"
                Write-Host 'Describe what happened and attach the ZIP to the issue.'
            }
            default { Write-Host 'Choose 1, 2, 3, 4 or Q.' }
        }
    } catch { Write-Host $_.Exception.Message }
}
