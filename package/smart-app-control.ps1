# Runs the packaged app under the Smart App Control rules that Microsoft ships as an example policy with Windows. Needs an
# administrator on a machine that will be thrown away: it switches on a policy that blocks unsigned programs.
#   Stage 'on'  : enforce Microsoft's rules as they are.
#   Stage 'sign': also trust the test certificate, which stands in for the signature that the Store puts on the package.
param([Parameter(Mandatory)][ValidateSet('on', 'sign')][string]$Stage, [string]$Certificate, [string]$Tools)
$ErrorActionPreference = 'Stop'
$xml = "$env:TEMP\sac.xml"
if ($Stage -eq 'on') {
    Copy-Item "$env:windir\schemas\CodeIntegrity\ExamplePolicies\SmartAppControl.xml" $xml
    attrib -r $xml
    # The one rule that marks the policy as the real Smart App Control is refused in anyone else's policy; Microsoft says to remove it.
    $p = [xml](Get-Content $xml -Raw)
    foreach ($r in @($p.SiPolicy.Rules.Rule)) { if ($r.Option -eq 'Enabled:Conditional Windows Lockdown Policy') { [void]$p.SiPolicy.Rules.RemoveChild($r) } }
    $p.Save($xml)
    Set-RuleOption -FilePath $xml -Option 3 -Delete      # audit mode off: block, do not just record
    Set-RuleOption -FilePath $xml -Option 6              # accept this unsigned copy of the policy
    Set-RuleOption -FilePath $xml -Option 16             # replace it without a restart
    Set-CIPolicyIdInfo -FilePath $xml -PolicyName 'Smart App Control rules' -ResetPolicyID
}
else {
    Add-SignerRule -FilePath $xml -CertificatePath $Certificate -User
    $rules = foreach ($t in $Tools.Split(",")) { New-CIPolicyRule -DriverFilePath $t -Level Hash }      # the test programs are unsigned too
    Merge-CIPolicy -PolicyPaths $xml -OutputFilePath $xml -Rules $rules | Out-Null
}
$guid = ([xml](Get-Content $xml -Raw)).SiPolicy.PolicyID
ConvertFrom-CIPolicy -XmlFilePath $xml -BinaryFilePath "$env:TEMP\$guid.cip" | Out-Null
CiTool.exe --update-policy "$env:TEMP\$guid.cip" -json
(CiTool.exe -lp -json | ConvertFrom-Json).Policies | Where-Object { $_.PolicyID -eq $guid.Trim('{}') } | Format-List PolicyID, FriendlyName, IsEnforced, IsAuthorized
