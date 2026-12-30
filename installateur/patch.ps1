# MARVEL ALLIES, par FoxFlashFR : textes et menus du jeu (lance par le lanceur)
param([string]$Action='installer',[string]$Jeu='',[switch]$SansPause,[switch]$Lanceur)
# Actions : installer, desinstaller, et depuis le lanceur : francais, anglais (textes du jeu seulement)
$ErrorActionPreference='Stop'
$Ici=$PSScriptRoot
if(-not $Jeu){$Jeu=[IO.Path]::Combine((Split-Path -Parent $Ici),'game','mua2')}
$Sauv=[IO.Path]::Combine($Ici,'sauvegarde')
$SauvV1=[IO.Path]::Combine($Ici,'sauvegarde_anglais')
$Langue=[IO.Path]::Combine($Ici,'langue.txt')
$Anglais=($Action -eq 'anglais')
function Fin([int]$code){ if(-not $SansPause){ Write-Host ''; Read-Host 'Appuie sur Entree pour fermer' | Out-Null }; exit $code }
function Lire([IO.Stream]$s,[long]$pos,[int]$n){
  [void]$s.Seek($pos,'Begin'); $b=New-Object byte[] $n; $k=0
  while($k -lt $n){ $r=$s.Read($b,$k,$n-$k); if($r -le 0){ throw 'lecture incomplete' }; $k+=$r }
  return ,$b
}
function Memes([byte[]]$a,[byte[]]$b){ return ([Convert]::ToBase64String($a) -eq [Convert]::ToBase64String($b)) }
function Empreinte([byte[]]$a,[byte[]]$b){
  $h=[Security.Cryptography.SHA1]::Create()
  [void]$h.TransformBlock($a,0,$a.Length,$a,0); [void]$h.TransformFinalBlock($b,0,$b.Length)
  return ,$h.Hash
}
function Chemin([string]$base,[string]$rel){ 
  # DLC : le jeu les lit dans user_data, pas dans son dossier
  if($base -eq $Jeu -and $rel.StartsWith('dlc/')){ $base=[IO.Path]::Combine((Split-Path -Parent $Ici),'user_data','mua2','0000000000000000','4156082F'); $rel='00000002/'+$rel.Substring(4) }
  return [IO.Path]::Combine($base,$rel.Replace('/',[string][IO.Path]::DirectorySeparatorChar)) }

# Sauvegarde d'un fichier modifie sur place : taille d'origine, debut et fin d'origine
function Restaurer([string]$rel){
  $f=Chemin $Jeu $rel; $s=(Chemin $Sauv $rel)+'.orig'
  if(-not (Test-Path -LiteralPath $s)){ return $false }
  if(-not (Test-Path -LiteralPath $f)){ [IO.File]::Delete($s); return $false }
  $b=[IO.File]::ReadAllBytes($s); $taille=[BitConverter]::ToInt64($b,0); $tete=[BitConverter]::ToInt32($b,8); $pos=[BitConverter]::ToInt64($b,12)
  $o=[IO.File]::Open($f,'Open','ReadWrite','None')
  try{
    if($o.Length -lt $pos){ throw "fichier abime : $rel" }
    $fin=$b.Length-20-$tete
    [void]$o.Seek($pos,'Begin'); $o.Write($b,20+$tete,$fin); $o.SetLength($taille)
    [void]$o.Seek(0,'Begin'); $o.Write($b,20,$tete); $o.Flush()
  } finally { $o.Close() }
  [IO.File]::Delete($s); return $true
}
function RestaurerTout{
  $n=0
  if(Test-Path -LiteralPath $Sauv){
    foreach($x in @(Get-ChildItem -LiteralPath $Sauv -Recurse -File -Filter '*.orig')){
      $rel=$x.FullName.Substring($Sauv.Length+1); $rel=$rel.Substring(0,$rel.Length-5).Replace('\','/')
      if(Restaurer $rel){ $n++ }
    }
  }
  # fichiers sauvegardes par la version de test 0.1
  if(Test-Path -LiteralPath $SauvV1){
    foreach($x in @(Get-ChildItem -LiteralPath $SauvV1 -Recurse -File)){
      $rel=$x.FullName.Substring($SauvV1.Length+1).Replace('\','/')
      Copy-Item -LiteralPath $x.FullName -Destination (Chemin $Jeu $rel) -Force; $n++
    }
    Remove-Item -LiteralPath $SauvV1 -Recurse -Force
  }
  return $n
}
# Fichiers deja traduits mais sauvegarde perdue (dossier marvel-allies supprime ou remplace) :
# on recree la sauvegarde a partir de origine.dat
function Reparer{
  $c=[IO.Path]::Combine($Ici,'origine.dat'); if(-not (Test-Path -LiteralPath $c)){ return 0 }
  $n=0; $d=[IO.File]::OpenRead($c); $r=New-Object IO.BinaryReader($d)
  try{
    if([Text.Encoding]::ASCII.GetString($r.ReadBytes(8)) -ne 'MUA2OR01'){ throw 'origine.dat est abime, relance l''installateur' }
    $nb=$r.ReadInt32()
    for($i=0;$i -lt $nb;$i++){
      $type=[char]$r.ReadByte(); $l=$r.ReadUInt16(); $rel=[Text.Encoding]::UTF8.GetString($r.ReadBytes($l))
      $taille=$r.ReadInt64(); $pos=$r.ReadInt64(); $lt=$r.ReadInt32(); $lq=$r.ReadInt32(); $t=$r.ReadBytes($lt); $q=$r.ReadBytes($lq)
      $f=Chemin $Jeu $rel; $s=(Chemin $Sauv $rel)+'.orig'
      if((Test-Path -LiteralPath $s) -or (Test-Path -LiteralPath (Chemin $SauvV1 $rel)) -or -not (Test-Path -LiteralPath $f)){ continue }
      $o=[IO.File]::OpenRead($f)
      try{
        if($type -eq 'P'){
          if($o.Length -lt $taille){ continue }
          if(-not (Memes (Lire $o ($o.Length-$lq) $lq) $q)){ continue }
          if($o.Length -eq $taille -and (Memes (Lire $o 0 $lt) $t)){ continue }
        } elseif($o.Length -eq $taille -and (Memes (Lire $o 0 $lt) $t)){ continue }
      } finally { $o.Close() }
      [void][IO.Directory]::CreateDirectory((Split-Path -Parent $s))
      $w=New-Object IO.BinaryWriter([IO.File]::Create($s+'.tmp'))
      $w.Write([long]$taille); $w.Write([int]$lt); $w.Write([long]$pos); $w.Write($t); $w.Write($q); $w.Close()
      [IO.File]::Move($s+'.tmp',$s); $n++
    }
  } finally { $d.Close() }
  return $n
}
# Options ajoutees au menu Graphics du lanceur (TAA, Frame generation, Black bars) : un seul fichier, version.dll
$Dll=[IO.Path]::Combine((Split-Path -Parent $Ici),'version.dll')
function DllAMoi{ return ([Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($Dll)) -match 'patch-graphique\.log|marvel-allies\.log') }
function PoserDll{
  $src=[IO.Path]::Combine($Ici,'version.dll')
  if(-not (Test-Path -LiteralPath $src)){ Write-Host 'Nouveau lanceur non installe : version.dll manque (antivirus ?).' -ForegroundColor Yellow; return }
  try{
    if((Test-Path -LiteralPath $Dll) -and -not (DllAMoi)){ Write-Host 'Nouveau lanceur non installe : un autre mod utilise deja version.dll.' -ForegroundColor Yellow; return }
    [IO.File]::WriteAllBytes($Dll,[IO.File]::ReadAllBytes($src))
    Write-Host 'Nouveau lanceur installe : francais, style comics, manette et reglages graphiques.' -ForegroundColor Green
  }catch{ Write-Host ('Nouveau lanceur non installe : '+$_.Exception.Message) -ForegroundColor Yellow }
}
function RetirerDll{
  if((Test-Path -LiteralPath $Dll) -and (DllAMoi)){
    [IO.File]::Delete($Dll); foreach($j in 'patch-graphique.log','marvel-allies.log'){ [IO.File]::Delete([IO.Path]::Combine((Split-Path -Parent $Ici),$j)) }
    Write-Host 'Lanceur d''origine remis.'
  }
}
try{
  if(-not (Test-Path -LiteralPath (Chemin $Jeu 'default.xex'))){
    Write-Host 'ERREUR : jeu introuvable.' -ForegroundColor Red
    Write-Host 'Le dossier marvel-allies doit etre a cote de marvel_ultimate_alliance_bundle.exe'; Fin 1
  }
  $noms='marvel_ultimate_alliance*'; if($Lanceur){ $noms='marvel_ultimate_alliance_mua*' }
  if(Get-Process -Name $noms -ErrorAction SilentlyContinue){ Write-Host 'ERREUR : ferme le jeu avant de continuer.' -ForegroundColor Red; Fin 1 }
  $m=Reparer
  if($m){ Write-Host "Sauvegarde manquante recreee pour $m fichiers." }
  $n=RestaurerTout
  if($Action -eq 'restaurer'){ Write-Host "Fichiers d'origine remis ($n)."; Fin 0 }
  if($Action -eq 'desinstaller'){
    RetirerDll
    [IO.File]::Delete($Langue)
    if($n){ Write-Host "Version anglaise remise en place ($n fichiers)." -ForegroundColor Green } else { Write-Host 'Rien a remettre : les textes sont deja ceux d''origine.' }
    Fin 0
  }
  $d=[IO.File]::OpenRead([IO.Path]::Combine($Ici,'patch.dat')); $r=New-Object IO.BinaryReader($d)
  try{
    if([Text.Encoding]::ASCII.GetString($r.ReadBytes(8)) -ne 'MUA2FR02'){ throw 'patch.dat est abime, relance l''installateur' }
    $nb=$r.ReadInt32(); $liste=@()
    # ecran 21:9 choisi dans le launcher : version des menus alignee pour ce format
    $large=$false; $ud=[IO.Path]::Combine((Split-Path -Parent $Ici),'user_data')
    foreach($c in @([IO.Path]::Combine($ud,'mua2','game_settings.toml'),[IO.Path]::Combine($ud,'settings.toml'))){
      if(Test-Path -LiteralPath $c){ $m=[regex]::Match([IO.File]::ReadAllText($c),'(?m)^\s*mua_aspect_ratio\s*=\s*"([^"]*)"'); if($m.Success){ $large=($m.Groups[1].Value -eq '21:9'); break } }
    }
    if($large){ Write-Host 'Format 21:9 detecte : menus alignes pour cet ecran.' }
    $cles=@{}
    # 1er passage : verification, rien n'est modifie
    Write-Host 'Verification des fichiers du jeu...'
    $pb=@()
    for($i=0;$i -lt $nb;$i++){
      $e=New-Object psobject -Property @{Type=[char]$r.ReadByte();Rel='';Taille=0;Tete=0;Noms=0;Sha=$null;H=0;A=0;Pos=0}
      $l=$r.ReadUInt16(); $e.Rel=[Text.Encoding]::UTF8.GetString($r.ReadBytes($l)); $e.Taille=$r.ReadInt64(); $e.Tete=[int]$r.ReadInt64(); $e.Noms=$r.ReadInt64()
      $e.Sha=$r.ReadBytes(20); $e.H=$r.ReadInt32(); $e.A=$r.ReadInt32(); $e.Pos=$d.Position; [void]$d.Seek([long]$e.H+$e.A,'Current')
      # E : anglais avec les corrections graphiques ; e : pareil, seulement en 21:9
      if($Anglais){ if($e.Type -ceq 'E' -or ($e.Type -ceq 'e' -and $large)){ $e.Type=[char]'P' } else { continue } }
      elseif($e.Type -ceq 'E' -or $e.Type -ceq 'e'){ continue }
      elseif($e.Type -ceq 'L'){ $cles[$e.Rel]=1; if(-not $large){ continue }; $e.Type=[char]'P' } elseif($large -and $cles.ContainsKey($e.Rel)){ continue }
      $f=Chemin $Jeu $e.Rel
      if(-not (Test-Path -LiteralPath $f)){ $pb+=($e.Rel+' (absent)'); continue }
      $o=[IO.File]::OpenRead($f)
      try{
        if($o.Length -ne $e.Taille){ $pb+=($e.Rel+' (taille differente)'); continue }
        if($e.Type -eq 'P'){ $t=Lire $o 0 $e.Tete; $q=Lire $o $e.Noms ([int]($o.Length-$e.Noms)) } else { $t=Lire $o 0 ([int]$o.Length); $q=New-Object byte[] 0 }
      } finally { $o.Close() }
      if(-not (Memes (Empreinte $t $q) $e.Sha)){ $pb+=($e.Rel+' (contenu different)'); continue }
      $liste+=$e
    }
    if($pb.Count){
      Write-Host "Ces fichiers ne correspondent pas a la version prevue, ils ne seront pas modifies :" -ForegroundColor Yellow
      $pb | Select-Object -First 15 | ForEach-Object { Write-Host "  $_" }
      if($pb.Count -gt 15){ Write-Host "  ... et $($pb.Count-15) autres" }
      if(-not $liste.Count){ throw 'aucun fichier a traduire' }
    }
    # 2e passage : sauvegarde puis modification
    if($Anglais){ Write-Host 'Retour des textes anglais...' } else { Write-Host 'Installation du francais...' }; $k=0
    foreach($e in $liste){
      $f=Chemin $Jeu $e.Rel; $s=(Chemin $Sauv $e.Rel)+'.orig'; [void][IO.Directory]::CreateDirectory((Split-Path -Parent $s))
      $o=[IO.File]::Open($f,'Open','ReadWrite','None')
      try{
        if($e.Type -eq 'P'){ $t=Lire $o 0 $e.Tete; $q=Lire $o $e.Noms ([int]($o.Length-$e.Noms)); $pos=$e.Noms }
        else { $t=Lire $o 0 ([int]$o.Length); $q=New-Object byte[] 0; $pos=[long]0 }
        $w=New-Object IO.BinaryWriter([IO.File]::Create($s+'.tmp'))
        $w.Write([long]$e.Taille); $w.Write([int]$t.Length); $w.Write([long]$pos); $w.Write($t); $w.Write($q); $w.Close()
        [IO.File]::Move($s+'.tmp',$s)
        [void]$d.Seek($e.Pos,'Begin'); $H=$r.ReadBytes($e.H); $A=$r.ReadBytes($e.A)
        if($e.Type -eq 'P'){
          [void]$o.Seek($e.Noms,'Begin'); $o.Write($A,0,$A.Length); $o.Write($q,0,$q.Length); $o.SetLength($o.Position)
          [void]$o.Seek(0,'Begin'); $o.Write($H,0,$H.Length)
        } else { [void]$o.Seek(0,'Begin'); $o.Write($H,0,$H.Length); $o.SetLength($H.Length) }
        $o.Flush()
      } finally { $o.Close() }
      $k++; Write-Progress -Activity 'Installation du francais' -Status $e.Rel -PercentComplete (100*$k/$liste.Count)
    }
    if($Anglais){ [IO.File]::WriteAllText($Langue,'en'); Write-Host "Textes anglais remis, corrections graphiques gardees ($k fichiers)." -ForegroundColor Green }
    else { [IO.File]::WriteAllText($Langue,'fr'); Write-Host "Francais installe : $k fichiers traduits. Lance le jeu !" -ForegroundColor Green }
    if($Action -eq 'installer'){ PoserDll }
  } finally { $d.Close() }
  Fin 0
}catch{
  Write-Host ("ERREUR : "+$_.Exception.Message) -ForegroundColor Red
  Write-Host 'Relance MARVEL ALLIES pour reessayer.'
  Fin 1
}
