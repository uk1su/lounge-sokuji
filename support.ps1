$ErrorActionPreference = 'Stop'
$obsProcs = @(Get-Process -Name obs64 -ErrorAction SilentlyContinue)
if ($obsProcs.Count -gt 0) {
  $ans = Read-Host 'OBSが起動中です。OBSを終了してアップデートを続行しますか？ [Y/N]'
  if ($ans -match '^(y|yes)$') {
    foreach ($p in $obsProcs) {
      if ($p.MainWindowHandle -ne [IntPtr]::Zero) {
        [void]$p.CloseMainWindow()
      }
    }
    $deadline = (Get-Date).AddSeconds(10)
    while ((Get-Process -Name obs64 -ErrorAction SilentlyContinue) -and (Get-Date) -lt $deadline) {
      Start-Sleep -Milliseconds 300
    }
    if (Get-Process -Name obs64 -ErrorAction SilentlyContinue) {
      throw 'OBSが時間内に終了しませんでした。手動でOBSを閉じてから再度実行してください。'
    }
  } else {
    Write-Host 'キャンセルしました。OBSを終了してから再度実行してください。'
    exit 0
  }
}

$packageRoot = Join-Path $PSScriptRoot 'mk8dx-quickscore'
$installedRoot = Join-Path $env:ProgramData 'obs-studio\plugins\mk8dx-quickscore'
$backupRoot = Join-Path $env:ProgramData ('OBS-Plugin-Backups\mk8dx-quickscore\' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$sourceDll = Join-Path $packageRoot 'bin\64bit\mk8dx-quickscore.dll'
if (-not (Test-Path -LiteralPath $sourceDll)) {
  throw '同梱DLLがありません。ZIPファイルを右クリック→「すべて展開」してから update.bat（または install.bat）を実行してください。'
}

$isUpdate = Test-Path -LiteralPath $installedRoot
if ($isUpdate) {
  Write-Host '既存のインストールを検出しました（タグ・ユーザーID・設定はそのまま引き継がれます）。アップデートします...'
  New-Item -ItemType Directory -Path $backupRoot -Force | Out-Null
  Get-ChildItem -LiteralPath $installedRoot -Force | Copy-Item -Destination $backupRoot -Recurse -Force
  Write-Host "既存版バックアップ: $backupRoot"
} else {
  Write-Host '新規インストールを開始します...'
}

New-Item -ItemType Directory -Path $installedRoot -Force | Out-Null
Get-ChildItem -LiteralPath $packageRoot -Force | Copy-Item -Destination $installedRoot -Recurse -Force
Get-ChildItem -LiteralPath $installedRoot -File -Recurse | Unblock-File -ErrorAction SilentlyContinue

$installedDll = Join-Path $installedRoot 'bin\64bit\mk8dx-quickscore.dll'
if ((Get-FileHash -LiteralPath $sourceDll -Algorithm SHA256).Hash -ne
    (Get-FileHash -LiteralPath $installedDll -Algorithm SHA256).Hash) {
  throw 'コピー後のDLLハッシュが一致しません。'
}

if ($isUpdate) {
  Write-Host 'アップデート完了！OBSを起動し「ドック → Lounge即時集計」を開いてください。'
} else {
  Write-Host 'インストール完了！OBSを起動し「ドック → Lounge即時集計」を開いてください。'
}
