<#
HORDAK RETROLAB updater. Windows PowerShell 5.1 (the one every Windows 10 and 11 has).

It installs newer builds of HORDAK RETROLAB from the newest successful run of this repository's
Windows job, with a read-only GitHub token that only this Windows user can decrypt.

Modes (use one):
  -RegisterTasks     create the two scheduled tasks (the installer runs this)
  -UnregisterTasks   remove them (the uninstaller runs this)
  -Silent            check, download and install a newer build, with no prompts (the tasks run this)
  -Interactive       the same check, with messages (Start menu: "Verificar atualizacoes")
  -SetToken          ask for the token, check it, and store it (Start menu: "Configurar token de atualizacao")
  -SelfTest          offline checks. With $env:HORDAK_TOKEN and -DryRunRunId, it also downloads and unpacks
                     that run's installer, without installing it (the Windows build runs this)

The token is kept in %LOCALAPPDATA%\HORDAK RETROLAB\github-token.dat, encrypted with Windows DPAPI for this
user. This script never prints it, and it is not in the repository.
#>
[CmdletBinding()]
param(
    [switch]$Silent,
    [switch]$Interactive,
    [switch]$SetToken,
    [switch]$RegisterTasks,
    [switch]$UnregisterTasks,
    [switch]$SelfTest,
    [string]$DryRunRunId = ""
)

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"
[System.Net.ServicePointManager]::SecurityProtocol = [System.Net.SecurityProtocolType]::Tls12

$AppName = "HORDAK RETROLAB"
$Repo = "markybu/hordak-retrolab"
$WorkflowFile = "build.yml"
$Branch = "main"
$ArtifactName = "HORDAK-RETROLAB-windows-setup"
$UninstallKey = "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{BFDC4983-EFB7-45C7-A8BE-293B5F930317}_is1"
$LogonTask = "HORDAK RETROLAB update (logon)"
$PeriodicTask = "HORDAK RETROLAB update (every 6 hours)"
$DataDir = Join-Path $env:LOCALAPPDATA $AppName
$TokenFile = Join-Path $DataDir "github-token.dat"
$LogFile = Join-Path $DataDir "updates.log"
$ShowMessages = ([bool]$Interactive) -or ([bool]$SetToken) -or ([bool]$SelfTest)

function Write-Message([string]$Text) {
    if ($ShowMessages) { Write-Host $Text }
}

function Write-Log([string]$Text) {
    New-Item -ItemType Directory -Force -Path $DataDir | Out-Null
    $line = ("{0:yyyy-MM-dd HH:mm:ss}  {1}" -f (Get-Date), $Text)
    Add-Content -LiteralPath $LogFile -Value $line -Encoding UTF8
    Write-Message $Text
}

function Save-Token([System.Security.SecureString]$Secure) {
    New-Item -ItemType Directory -Force -Path $DataDir | Out-Null
    ConvertFrom-SecureString -SecureString $Secure | Set-Content -LiteralPath $TokenFile -Encoding ASCII
}

function Get-Token {
    if (-not (Test-Path -LiteralPath $TokenFile)) { return $null }
    $encrypted = (Get-Content -LiteralPath $TokenFile -Raw).Trim()
    $secure = ConvertTo-SecureString -String $encrypted
    $bstr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secure)
    try {
        return [Runtime.InteropServices.Marshal]::PtrToStringBSTR($bstr)
    }
    finally {
        [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($bstr)
    }
}

function Get-GitHubHeaders([string]$Token) {
    return @{
        "Authorization"        = "Bearer $Token"
        "Accept"               = "application/vnd.github+json"
        "X-GitHub-Api-Version" = "2022-11-28"
        "User-Agent"           = "HORDAK-RETROLAB-updater"
    }
}

function Invoke-GitHubApi([string]$Url, [string]$Token) {
    return Invoke-RestMethod -Uri $Url -Headers (Get-GitHubHeaders $Token) -Method Get
}

function Save-ArtifactZip([string]$ArchiveUrl, [string]$Token, [string]$Destination) {
    # GitHub answers the archive address with a redirect to a short-lived download address. That address
    # must not get the token, so the redirect is read here and the file is then fetched without it.
    $request = [System.Net.HttpWebRequest]::Create($ArchiveUrl)
    $request.Method = "GET"
    $request.AllowAutoRedirect = $false
    $request.UserAgent = "HORDAK-RETROLAB-updater"
    $request.Accept = "application/vnd.github+json"
    $request.Headers.Add("Authorization", "Bearer $Token")
    try {
        $response = $request.GetResponse()
    }
    catch [System.Net.WebException] {
        if (-not $_.Exception.Response) { throw }
        $response = $_.Exception.Response
    }
    try {
        $status = [int]$response.StatusCode
        $location = $response.Headers["Location"]
    }
    finally {
        $response.Close()
    }
    if ($status -lt 300 -or $status -ge 400 -or -not $location) {
        throw "GitHub did not give a download address for the installer (HTTP $status)."
    }
    Invoke-WebRequest -Uri $location -OutFile $Destination -UseBasicParsing
}

function Get-InstalledVersion {
    $item = Get-ItemProperty -LiteralPath $UninstallKey -ErrorAction SilentlyContinue
    if ($item -and $item.DisplayVersion) { return [string]$item.DisplayVersion }
    return $null
}

function Get-BuildNumber([string]$Version) {
    # The installer is versioned 0.2.0.<build>, where <build> is the run number of the Windows job.
    $parts = $Version.Split(".")
    if ($parts.Count -eq 4) { return [int]$parts[3] }
    return 0
}

function Test-InUse([string]$Path) {
    # A file that another program has open cannot be opened here for writing, so the install would fail.
    if (-not (Test-Path -LiteralPath $Path)) { return $false }
    try {
        $stream = [System.IO.File]::Open($Path, [System.IO.FileMode]::Open, [System.IO.FileAccess]::ReadWrite, [System.IO.FileShare]::None)
        $stream.Close()
        return $false
    }
    catch {
        return $true
    }
}

function Test-IsAdministrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

function Get-WindowsPowerShell {
    return Join-Path $env:SystemRoot "System32\WindowsPowerShell\v1.0\powershell.exe"
}

function Register-UpdateTasks {
    $user = [Security.Principal.WindowsIdentity]::GetCurrent().Name
    $arguments = "-NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File `"$PSCommandPath`" -Silent"
    $action = New-ScheduledTaskAction -Execute (Get-WindowsPowerShell) -Argument $arguments
    $principal = New-ScheduledTaskPrincipal -UserId $user -LogonType Interactive -RunLevel Highest
    $settings = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -StartWhenAvailable -MultipleInstances IgnoreNew -ExecutionTimeLimit (New-TimeSpan -Hours 1)
    $atLogon = New-ScheduledTaskTrigger -AtLogOn -User $user
    $atLogon.Delay = "PT1M"
    $every6Hours = New-ScheduledTaskTrigger -Once -At (Get-Date).AddMinutes(10) -RepetitionInterval (New-TimeSpan -Hours 6) -RepetitionDuration (New-TimeSpan -Days 3650)
    Register-ScheduledTask -TaskName $LogonTask -Action $action -Principal $principal -Settings $settings -Trigger $atLogon -Force | Out-Null
    Register-ScheduledTask -TaskName $PeriodicTask -Action $action -Principal $principal -Settings $settings -Trigger $every6Hours -Force | Out-Null
}

function Unregister-UpdateTasks {
    foreach ($name in @($LogonTask, $PeriodicTask)) {
        Unregister-ScheduledTask -TaskName $name -Confirm:$false -ErrorAction SilentlyContinue
    }
}

function Invoke-UpdateCheck {
    $token = Get-Token
    if (-not $token) {
        Write-Log "Sem token salvo. Use 'Configurar token de atualizacao' no menu Iniciar."
        return 0
    }
    $installed = Get-InstalledVersion
    if (-not $installed) {
        Write-Log "HORDAK RETROLAB nao esta instalado (nao ha registro em Aplicativos instalados)."
        return 1
    }
    $installedBuild = Get-BuildNumber $installed

    $runsUrl = "https://api.github.com/repos/$Repo/actions/workflows/$WorkflowFile/runs?branch=$Branch&status=success&per_page=1"
    $runs = Invoke-GitHubApi $runsUrl $token
    $run = @($runs.workflow_runs)[0]
    if (-not $run) {
        Write-Log "Ainda nao ha execucao bem-sucedida do build de Windows em $Branch."
        return 0
    }
    if ([int]$run.run_number -le $installedBuild) {
        Write-Log "Ja esta na versao mais nova (build instalado $installedBuild; o mais novo e $($run.run_number))."
        return 0
    }

    $artifactsUrl = "https://api.github.com/repos/$Repo/actions/runs/$($run.id)/artifacts"
    $artifacts = Invoke-GitHubApi $artifactsUrl $token
    $artifact = @($artifacts.artifacts | Where-Object { $_.name -eq $ArtifactName -and -not $_.expired })[0]
    if (-not $artifact) {
        Write-Log "A execucao $($run.run_number) nao tem o instalador."
        return 0
    }

    $programFile = Join-Path $env:ProgramFiles "$AppName\$AppName.exe"
    $pluginFile = Join-Path $env:CommonProgramFiles "VST3\$AppName.vst3\Contents\x86_64-win\$AppName.vst3"
    foreach ($file in @($pluginFile, $programFile)) {
        if (Test-InUse $file) {
            Write-Log "O plugin ou o programa esta em uso (a DAW esta aberta?). Tento de novo mais tarde."
            return 0
        }
    }

    $download = Join-Path $DataDir "download"
    if (Test-Path -LiteralPath $download) { Remove-Item -LiteralPath $download -Recurse -Force }
    New-Item -ItemType Directory -Force -Path $download | Out-Null
    $zip = Join-Path $download "installer.zip"
    Write-Log "Baixando o build $($run.run_number)..."
    Save-ArtifactZip ($artifact.archive_download_url) $token $zip

    $unpacked = Join-Path $download "unpacked"
    Expand-Archive -LiteralPath $zip -DestinationPath $unpacked -Force
    $setup = Get-ChildItem -LiteralPath $unpacked -Recurse -Filter "HORDAK-RETROLAB-*-setup.exe" | Select-Object -First 1
    if (-not $setup) { throw "O arquivo baixado nao tem o instalador dentro." }

    $components = "plugin"
    if (Test-Path -LiteralPath $programFile) { $components = "plugin,standalone" }
    Write-Log "Instalando o build $($run.run_number) ($($setup.Name)), componentes: $components."
    $install = Start-Process -FilePath $setup.FullName -ArgumentList "/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /SP- /COMPONENTS=`"$components`"" -Wait -PassThru
    if ($install.ExitCode -ne 0) {
        Write-Log "A instalacao nao terminou (codigo $($install.ExitCode)). Tento de novo na proxima verificacao."
        return 1
    }
    Write-Log "Atualizado. Versao instalada agora: $(Get-InstalledVersion)."
    return 0
}

function Invoke-SetToken {
    Write-Host "Cole o token do GitHub e aperte Enter. A tela nao mostra o texto."
    $secure = Read-Host "Token" -AsSecureString
    $bstr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secure)
    try {
        $plain = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($bstr)
    }
    finally {
        [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($bstr)
    }
    $plain = ([string]$plain).Trim()
    if (-not $plain) {
        Write-Host "Nada foi colado. Rode de novo e cole o token."
        return 1
    }
    try {
        $null = Invoke-GitHubApi "https://api.github.com/repos/$Repo/actions/workflows/$WorkflowFile" $plain
    }
    catch {
        Write-Host "O GitHub recusou este token. Confira o repositorio markybu/hordak-retrolab e a permissao Actions em somente leitura."
        return 1
    }
    Save-Token (ConvertTo-SecureString -String $plain -AsPlainText -Force)
    Write-Host "Token salvo. Ele fica criptografado para este usuario do Windows."
    return 0
}

function Invoke-SelfTest {
    $script:failures = 0
    function Test-Step([string]$Name, [bool]$Passed) {
        if ($Passed) {
            Write-Host "ok    $Name"
        }
        else {
            Write-Host "FAIL  $Name"
            $script:failures++
        }
    }

    # The test uses its own folder, so it never touches a real token or log.
    $script:DataDir = Join-Path $env:TEMP ("hordak-selftest-" + [guid]::NewGuid().ToString("N"))
    $script:TokenFile = Join-Path $script:DataDir "github-token.dat"
    $script:LogFile = Join-Path $script:DataDir "updates.log"
    New-Item -ItemType Directory -Force -Path $script:DataDir | Out-Null

    Test-Step "build number is the fourth part of the version" ((Get-BuildNumber "0.2.0.123") -eq 123)
    Test-Step "a version without a build number counts as 0" ((Get-BuildNumber "0.2.0") -eq 0)
    Test-Step "a later build compares as newer" ((Get-BuildNumber "0.2.0.130") -gt (Get-BuildNumber "0.2.0.123"))

    Save-Token (ConvertTo-SecureString "selftest-token" -AsPlainText -Force)
    Test-Step "the saved token reads back" ((Get-Token) -eq "selftest-token")
    $stored = Get-Content -LiteralPath $script:TokenFile -Raw
    Test-Step "the token is not stored as plain text" (-not ($stored -match "selftest-token"))

    Test-Step "a missing file is not in use" (-not (Test-InUse (Join-Path $script:DataDir "missing.dll")))
    Test-Step "the log can be written" ((Write-Log "selftest") -eq $null)
    Test-Step "the log has the line" ((Get-Content -LiteralPath $script:LogFile -Raw) -match "selftest")

    if ($DryRunRunId -and -not $env:HORDAK_TOKEN) {
        Test-Step "HORDAK_TOKEN is set for the dry run" $false
    }
    if ($DryRunRunId -and $env:HORDAK_TOKEN) {
        try {
            $artifacts = Invoke-GitHubApi "https://api.github.com/repos/$Repo/actions/runs/$DryRunRunId/artifacts" $env:HORDAK_TOKEN
            $artifact = @($artifacts.artifacts | Where-Object { $_.name -eq $ArtifactName -and -not $_.expired })[0]
            Test-Step "run $DryRunRunId has the installer artifact" ([bool]$artifact)
            if ($artifact) {
                $zip = Join-Path $script:DataDir "installer.zip"
                Save-ArtifactZip ($artifact.archive_download_url) $env:HORDAK_TOKEN $zip
                $unpacked = Join-Path $script:DataDir "unpacked"
                Expand-Archive -LiteralPath $zip -DestinationPath $unpacked -Force
                $setup = Get-ChildItem -LiteralPath $unpacked -Recurse -Filter "HORDAK-RETROLAB-*-setup.exe" | Select-Object -First 1
                Test-Step "the download unpacks an installer" ([bool]$setup)
                if ($setup) {
                    $size = (Get-Item -LiteralPath $setup.FullName).Length
                    Test-Step "the installer is a real file (over 1 MB)" ($size -gt 1MB)
                    Write-Host ("      " + $setup.Name + ": " + $size + " bytes")
                }
            }
        }
        catch {
            Test-Step ("dry run against run " + $DryRunRunId + ": " + $_.Exception.Message) $false
        }
    }

    Remove-Item -LiteralPath $script:DataDir -Recurse -Force -ErrorAction SilentlyContinue
    Write-Host ("failures: " + $script:failures)
    if ($script:failures -eq 0) { return 0 }
    return 1
}

# Dispatch.
if ($RegisterTasks) { Register-UpdateTasks; exit 0 }
if ($UnregisterTasks) { Unregister-UpdateTasks; exit 0 }
if ($SelfTest) { exit (Invoke-SelfTest) }

if ($SetToken) {
    # The Start menu window closes when the script ends, so keep it open until the result has been read.
    $code = 1
    try { $code = Invoke-SetToken } catch { Write-Host ("Falha: " + $_.Exception.Message) }
    Read-Host "Pressione Enter para fechar" | Out-Null
    exit $code
}

if ($Interactive) {
    if (-not (Test-IsAdministrator)) {
        # Installing needs administrator rights, so the check runs again elevated (Windows asks once).
        $arguments = "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`" -Interactive"
        try {
            Start-Process -FilePath (Get-WindowsPowerShell) -ArgumentList $arguments -Verb RunAs
        }
        catch {
            Write-Host "Sem permissao de administrador: a verificacao nao foi feita."
            Read-Host "Pressione Enter para fechar" | Out-Null
            exit 1
        }
        exit 0
    }
    $code = 1
    try {
        $code = Invoke-UpdateCheck
    }
    catch {
        Write-Log ("Falha na atualizacao: " + $_.Exception.Message)
    }
    Read-Host "Pressione Enter para fechar" | Out-Null
    exit $code
}

# Silent (the scheduled tasks): write to the log only.
try {
    exit (Invoke-UpdateCheck)
}
catch {
    Write-Log ("Falha na atualizacao: " + $_.Exception.Message)
    exit 1
}
