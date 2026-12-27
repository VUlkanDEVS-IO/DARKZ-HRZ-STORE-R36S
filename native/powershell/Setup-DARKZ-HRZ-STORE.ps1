[CmdletBinding()]
param(
 [ValidateSet("Menu","Prepare","Build","Package","All")][string]$Mode="Menu",
 [string]$RepoRoot=(Resolve-Path (Join-Path $PSScriptRoot "../../")).Path
)
$ErrorActionPreference="Stop"
$script:Steps=@()
function Add-Step([string]$Name,[scriptblock]$Action){$script:Steps += [pscustomobject]@{Name=$Name;Action=$Action;Status="[Pendente]";Detail=""}}
function Show-Steps{
 Clear-Host
 Write-Host "DARKZ HRZ STORE — ASSISTENTE DE PORT PARA R36S" -ForegroundColor Green
 Write-Host "Projeto: $RepoRoot";Write-Host ""
 foreach($s in $script:Steps){$color=switch($s.Status){"[Concluído]"{ "Green" }"[Em andamento]"{ "Yellow" }"[Erro]"{ "Red" }default{ "DarkGray" }};Write-Host ("{0,-16} {1}" -f $s.Status,$s.Name) -ForegroundColor $color;if($s.Detail){Write-Host "                 $($s.Detail)" -ForegroundColor DarkGray}}
 Write-Host ""
}
Add-Step "Verificar ferramentas" {
 $missing=@();foreach($cmd in @("cmake","git")){if(-not(Get-Command $cmd -ErrorAction SilentlyContinue)){$missing+=$cmd}}
 if($missing.Count){throw "Ferramentas ausentes: $($missing -join ', ')." };return "CMake e Git detectados."
}
Add-Step "Verificar fontes e assets" {
 foreach($p in @("native/CMakeLists.txt","native/src/main.cpp","native/data/store.json","native/data/ports.json","assets")){if(-not(Test-Path(Join-Path $RepoRoot $p))){throw "Falta $p"}}
 return "Fontes e arquivos visuais encontrados."
}
Add-Step "Verificar dependências SDL2" {
 $pkg=Get-Command pkg-config -ErrorAction SilentlyContinue
 if($pkg){foreach($lib in @("sdl2","SDL2_image","SDL2_ttf","libcurl")){& pkg-config --exists $lib;if($LASTEXITCODE -ne 0){throw "Dependência ausente: $lib"}};return "SDL2, SDL2_image, SDL2_ttf e libcurl detectados."}
 if($env:OS -eq "Windows_NT"){return [pscustomobject]@{Pending=$true;Detail="Instale SDL2, SDL2_image, SDL2_ttf e libcurl por MSYS2/vcpkg e configure o CMake toolchain."}}
 throw "pkg-config não encontrado. Instale as dependências de desenvolvimento."
}
Add-Step "Compilar para teste" {
 $build=Join-Path $RepoRoot "native/build-powershell"
 cmake -S (Join-Path $RepoRoot "native") -B $build -DCMAKE_BUILD_TYPE=Release;if($LASTEXITCODE -ne 0){throw "CMake configure falhou."}
 cmake --build $build --config Release --parallel 2;if($LASTEXITCODE -ne 0){throw "Compilação falhou."}
 return "Build desktop concluída. Para R36S, compile ARM64 com sysroot compatível."
}
Add-Step "Executar testes" {
 $build=Join-Path $RepoRoot "native/build-powershell";ctest --test-dir $build --output-on-failure;if($LASTEXITCODE -ne 0){throw "Testes falharam."};return "Testes automatizados passaram."
}
Add-Step "Empacotar ZIP" {
 $pack=Join-Path $RepoRoot "native/scripts/package.sh";$bash=Get-Command bash -ErrorAction SilentlyContinue
 if(-not $bash){return [pscustomobject]@{Pending=$true;Detail="Execute bash native/scripts/package.sh em Linux/Git Bash depois de gerar o binário ARM64."}}
 & $bash.Source $pack;if($LASTEXITCODE -ne 0){throw "Empacotamento falhou."}
 return "ZIP criado em native/dist."
}
Add-Step "Preparar cartão SD" {return [pscustomobject]@{Pending=$true;Detail="Faça backup. Não formate. Extraia ZIP em /roms/ports preservando launcher e darkz-hrz-store/."}}
Add-Step "Configurar USB Wi-Fi" {return [pscustomobject]@{Pending=$true;Detail="No R36S execute status e scan; conectar exige chipset/driver compatível, wpa_supplicant e root."}}
Add-Step "Validar no R36S" {return [pscustomobject]@{Pending=$true;Detail="Teste LCD 640x480, B/A/X/Y, D-pad, analógico, L1/R1, login, ROM downloads e START+SELECT."}}
function Invoke-Step($s){
 $s.Status="[Em andamento]";Show-Steps
 try{$result=& $s.Action;if($result -is [pscustomobject] -and $result.Pending){$s.Status="[Pendente]";$s.Detail=$result.Detail}else{$s.Status="[Concluído]";if($result -is [string]){$s.Detail=$result}}}
 catch{$s.Status="[Erro]";$s.Detail=$_.Exception.Message;Show-Steps;throw}
 Show-Steps
}
function Invoke-Mode([string]$m){
 $count=switch($m){"Prepare"{3}"Build"{5}"Package"{6}"All"{6}default{9}}
 for($i=0;$i -lt $count;$i++){Invoke-Step $script:Steps[$i]}
}
if($Mode -eq "Menu"){
 do{Show-Steps;Write-Host "[1] Preparar  [2] Build/testes  [3] Empacotar  [4] Fluxo automático  [Q] Sair";$choice=Read-Host "O que você quer fazer?";try{switch($choice.ToUpper()){"1"{Invoke-Mode "Prepare"}"2"{Invoke-Mode "Build"}"3"{Invoke-Mode "Package"}"4"{Invoke-Mode "All"}"Q"{return}}}catch{Write-Host "Erro: $($_.Exception.Message)" -ForegroundColor Red;Read-Host "ENTER para voltar"}}while($true)
}else{Invoke-Mode $Mode}
