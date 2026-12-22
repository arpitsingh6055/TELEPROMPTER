# Runs programs under the Smart App Control rules that Microsoft ships as an example policy with Windows. Needs an
# administrator on a machine that will be thrown away: it switches on a policy that blocks unsigned programs.
#   prepare : write two versions of the policy. 'on' is Microsoft's rules as they are. 'sign' also trusts the test
#             certificate, which stands in for the signature that the Store puts on the package, and the test programs.
#   on, sign: enforce that version. This runs in the restricted PowerShell that the policy leaves, so it only starts CiTool.
param([Parameter(Mandatory)][ValidateSet('prepare', 'on', 'sign')][string]$Stage, [string]$Certificate, [string]$Tools)
$ErrorActionPreference = 'Stop'
if ($Stage -ne 'prepare') {
    CiTool.exe --update-policy "$PWD\sac-$Stage.cip" -json
    CiTool.exe -lp -json | Out-File policies.json
    $on = Select-String -Path policies.json -Pattern 'Smart App Control rules' -Context 4, 8 | Out-String
    "POLICY " + ($on -replace '\s+', ' ')
    return
}
$xml = "$PWD\sac-on.xml"
Copy-Item "$env:windir\schemas\CodeIntegrity\ExamplePolicies\SmartAppControl.xml" $xml
attrib -r $xml
# The one rule that marks the policy as the real Smart App Control is refused in anyone else's policy; Microsoft says to remove it.
$p = [xml](Get-Content $xml -Raw)
foreach ($r in @($p.SiPolicy.Rules.Rule)) { if ($r.Option -eq 'Enabled:Conditional Windows Lockdown Policy') { [void]$p.SiPolicy.Rules.RemoveChild($r); 'removed the marker rule' } }
$p.Save($xml)
Set-RuleOption -FilePath $xml -Option 3 -Delete      # audit mode off: block, do not just record
Set-RuleOption -FilePath $xml -Option 6              # accept this unsigned copy of the policy
Set-RuleOption -FilePath $xml -Option 16             # replace it without a restart
Set-CIPolicyIdInfo -FilePath $xml -PolicyName 'Smart App Control rules' -ResetPolicyID
Copy-Item $xml sac-sign.xml
Add-SignerRule -FilePath sac-sign.xml -CertificatePath $Certificate -User
$rules = foreach ($t in $Tools.Split(',')) { New-CIPolicyRule -DriverFilePath $t -Level Hash }
Merge-CIPolicy -PolicyPaths "$PWD\sac-sign.xml" -OutputFilePath "$PWD\sac-sign.xml" -Rules $rules | Out-Null
foreach ($s in 'on', 'sign') { ConvertFrom-CIPolicy -XmlFilePath "$PWD\sac-$s.xml" -BinaryFilePath "$PWD\sac-$s.cip" }
