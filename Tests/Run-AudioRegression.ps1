param(
    [Parameter(Mandatory = $true)][string]$JuceModulesPath
)

$ErrorActionPreference = 'Stop'
$repoDirectory = Split-Path -Parent $PSScriptRoot
$buildDirectory = Join-Path $repoDirectory 'Builds/VisualStudio2026'
$verificationDirectory = Join-Path $repoDirectory 'Builds/Verification'
$msbuildCommand = Get-Command msbuild -ErrorAction Stop

# Build the real application first. Reuse its objects with the same compiler
# settings, replacing only the GUI entry point with an offline console harness.
& $msbuildCommand.Source (Join-Path $buildDirectory 'DJApplication.sln') /m:2 /p:Configuration=Release /p:Platform=x64 "/p:JuceModulesPath=$JuceModulesPath" /nologo /v:minimal
if ($LASTEXITCODE -ne 0) { throw 'Application build failed.' }

New-Item -ItemType Directory -Path $verificationDirectory -Force | Out-Null
[xml]$project = Get-Content -LiteralPath (Join-Path $buildDirectory 'DJApplication_App.vcxproj') -Raw
$namespace = $project.DocumentElement.NamespaceURI
$manager = [System.Xml.XmlNamespaceManager]::new($project.NameTable)
$manager.AddNamespace('m', $namespace)

foreach ($node in @($project.SelectNodes('//m:ItemGroup/*', $manager))) {
    if ($node.LocalName -eq 'ProjectConfiguration') { continue }
    $null = $node.ParentNode.RemoveChild($node)
}
foreach ($node in $project.SelectNodes('//m:OutDir', $manager)) { $node.InnerText = "$verificationDirectory/bin/" }
foreach ($node in $project.SelectNodes('//m:IntDir', $manager)) { $node.InnerText = "$verificationDirectory/obj/" }
foreach ($node in $project.SelectNodes('//m:TargetName', $manager)) { $node.InnerText = 'AudioRegression' }
foreach ($node in $project.SelectNodes('//m:SubSystem', $manager)) { $node.InnerText = 'Console' }
foreach ($node in $project.SelectNodes('//m:Link/m:OutputFile', $manager)) { $node.InnerText = "$verificationDirectory/bin/AudioRegression.exe" }
foreach ($node in $project.SelectNodes('//m:AdditionalIncludeDirectories', $manager)) {
    $node.InnerText = $node.InnerText.Replace('..\..\JuceLibraryCode', (Join-Path $repoDirectory 'JuceLibraryCode'))
}

$items = $project.CreateElement('ItemGroup', $namespace)
$compile = $project.CreateElement('ClCompile', $namespace)
$compile.SetAttribute('Include', (Join-Path $PSScriptRoot 'AudioRegression.cpp'))
$null = $items.AppendChild($compile)
$objectDirectory = Join-Path $buildDirectory 'x64/Release/App'
foreach ($file in Get-ChildItem -LiteralPath $objectDirectory -Filter '*.obj' -File) {
    if ($file.Name -eq 'Main.obj') { continue }
    $object = $project.CreateElement('Object', $namespace)
    $object.SetAttribute('Include', $file.FullName)
    $null = $items.AppendChild($object)
}
$null = $project.DocumentElement.AppendChild($items)
$testProject = Join-Path $verificationDirectory 'AudioRegression.vcxproj'
$project.Save($testProject)

& $msbuildCommand.Source $testProject /m:2 /p:Configuration=Release /p:Platform=x64 "/p:JuceModulesPath=$JuceModulesPath" /nologo /v:minimal
if ($LASTEXITCODE -ne 0) { throw 'Regression harness build failed.' }
& (Join-Path $verificationDirectory 'bin/AudioRegression.exe') (Join-Path $verificationDirectory 'Data')
if ($LASTEXITCODE -ne 0) { throw 'Audio regression checks failed.' }
