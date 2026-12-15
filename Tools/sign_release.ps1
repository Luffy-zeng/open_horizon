# Run in PowerShell 7 on the build host after distribution.cmd succeeds.
# Provide an external PKCS12 keystore. Its password is read from the environment.
param(
    [Parameter(Mandatory=$true)][string]$Keystore,
    [string]$Alias='horizon-release',
    [ValidateSet('arm64','x64')][string[]]$Architectures=@('arm64','x64'),
    [string]$BuildTools='H:\UE\Android\SDK\build-tools\36.0.0',
    [string]$Jdk='H:\UE\Android\JDK'
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$ks=(Resolve-Path -LiteralPath $Keystore).Path
if ($ks.StartsWith("$root\", [StringComparison]::OrdinalIgnoreCase)) { throw 'Keep the key outside the project.' }
if (!$env:HORIZON_SIGNING_PASSWORD) { throw 'Set HORIZON_SIGNING_PASSWORD in this process only.' }
$out=Join-Path $root 'QA\Signed'
$null=New-Item -ItemType Directory -Path $out -Force
$expected=(Get-FileHash -LiteralPath "$root\Android\Horizon-release.cer").Hash
foreach($arch in $Architectures) {
    $source="$root\Binaries\Android\South-Android-Shipping-$arch.apk"
    $dest="$out\Horizon-$arch.apk"
    $badging=& "$BuildTools\aapt.exe" dump badging $source
    if($LASTEXITCODE -or $badging -match 'application-debuggable' -or
        $badging[0] -notlike "package: name='cn.southcircuit.horizon' *"){throw 'Unexpected Shipping APK'}
    & "$BuildTools\zipalign.exe" -c -P 16 4 $source
    if($LASTEXITCODE){throw 'Source APK does not meet 16 KiB alignment'}
    # API 23 is used here for signature compatibility testing. The app requires API 28.
    & "$Jdk\bin\java.exe" -Xmx512m -jar "$BuildTools\lib\apksigner.jar" sign --min-sdk-version 23 `
        --ks $ks --ks-type PKCS12 --ks-key-alias $Alias --ks-pass env:HORIZON_SIGNING_PASSWORD `
        --key-pass env:HORIZON_SIGNING_PASSWORD --v1-signer-name HORIZON --v1-signing-enabled true `
        --v2-signing-enabled true --v3-signing-enabled true --v4-signing-enabled false --out $dest $source
    if($LASTEXITCODE){throw 'Signing failed'}
    $verify=& "$Jdk\bin\java.exe" -Xmx512m -jar "$BuildTools\lib\apksigner.jar" verify --min-sdk-version 23 --verbose --print-certs $dest
    if($LASTEXITCODE -or $verify -notcontains "Signer #1 certificate SHA-256 digest: $expected"){ throw 'Unexpected release certificate' }
    foreach($scheme in 1,2,3){
        if(!($verify -match "^Verified using v$scheme scheme .*: true$")){throw "v$scheme failed"}
    }
    & "$BuildTools\zipalign.exe" -c -P 16 4 $dest
    if($LASTEXITCODE){throw 'APK alignment check failed'}
    Write-Output "Signed and verified v1/v2/v3 $arch $expected"
}
