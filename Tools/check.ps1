# Запуск проверок правил и захват кадров упакованной игры DX12 вне рабочего окна.
param([switch]$Stability,[switch]$Playback,[switch]$Juice,[string]$BuildRoot='Release/Windows')
$extra=if($Stability){'-SnakeStability'}else{''}
$ErrorActionPreference='Stop'
$project=Split-Path $PSScriptRoot
$exe=Join-Path $project "$BuildRoot/Snake/Binaries/Win64/Snake.exe"
$profile=Join-Path $project 'Saved/Verification'
New-Item -ItemType Directory -Force -Path $profile | Out-Null
$log=Join-Path $profile 'check.log'
$start=Get-Date
if($Juice){
    $log=Join-Path $profile 'juice.log'
    $extra='-SnakeJuiceCheck'
}
$process=Start-Process -WindowStyle Hidden -PassThru -Wait -FilePath $exe -ArgumentList "-RenderOffscreen -windowed -ResX=1600 -ResY=1000 -UserDir=$profile -abslog=$log -dx12 -benchmark -fps=40 -SnakeCheck $extra -unattended -nosplash"
if($process.ExitCode -ne 0){throw "Код выхода $($process.ExitCode)"}
if($Juice){
    if(!(Select-String -Path $log -SimpleMatch 'Fruit juice passed')){throw "Ошибка проверки брызг в $log"}
    $names=foreach($scene in 0..2){
        foreach($phase in 'Flight','Impact','Trail','Soak','Fade','Clean'){"Juice${scene}_$phase"}
    }
}else{
    foreach($message in 'Pickup rules passed','Pickup audio passed','Fruit audio passed: 70 stereo clips','Fruit shadows passed','Daylight and skin motion passed','Automatic weather passed','Cinematic weather passed','Fireworks passed','Round history passed','HUD atlases passed','First language selection passed','All languages passed','Snake rules passed','Wall rules passed','Feeding and fruit catalog passed','World audio passed','Snake menu and profile passed','Weather transitions passed','Dune and timer passed','Ray tracing is enabled'){
        if(!(Select-String -Path $log -SimpleMatch $message)){throw "Нет подтверждения $message"}
    }
    $names=@('NewGame','BombSetting','DaySettings','CameraStart','CameraMist','CameraRain','TiedResult','Salute','Finale','AfterSalute','Snake64','Snake110','Snake165','Snake213','Menu','Graphics','Record','Result','Bite','Fall','Records','Fruit0','Fruit1','Fruit2','Fruit3','Fruit4','Fruit5','Fruit6','Audio','Controls','Language','RainHome','RainField','RainLater','RainOnly','Fog','Viper','Adder','Worm','Dunes','Attack','Swallow','DuneResult','Rise','Intake','DuneAudio','RiseDown','RiseUp','RiseLeft','SandBend','MawSeam','WallOption','SteppeMenu','History')
    foreach($code in ((Get-Content "$project/Content/Interface/languages.tsv" -First 1) -split "`t")){$names+="Locale_$code"}
    foreach($tick in 0..5){$names+="SkinTurn$tick"}
    foreach($world in 0..4){
        foreach($phase in 0..3){$names+="Daylight${world}_$phase"}
        foreach($tick in 18,43,60,86){$names+="Wall${world}_$tick"}
        foreach($fruit in 0..6){$names+="Harvest${world}_$fruit","Contact${world}_$fruit","WetFruit${world}_$fruit"}
        foreach($tick in 73,77,81,88){$names+="Feeding${world}_$tick"}
    }
    if($Stability){$names+=@(44..59)+@(190..200) | ForEach-Object { 'Series{0:D3}' -f $_ }}
}
if(Select-String -Path $log -Pattern 'Error:|Fatal error|Assertion failed'){throw "Ошибки в $log"}
foreach($name in $names){
    $frame=Get-ChildItem -Path $profile -Filter "$name.png" -Recurse | Where-Object LastWriteTime -ge $start
    if(!$frame){throw "Нет кадра $name"}
    $frame.FullName
}
if($Playback){
    $audioLog=Join-Path $profile 'playback.log'
    $audioRun=Start-Process -WindowStyle Hidden -PassThru -Wait -FilePath $exe -ArgumentList "-RenderOffscreen -windowed -ResX=960 -ResY=600 -UserDir=$profile -abslog=$audioLog -dx12 -SnakeCheck -SnakeAudioCheck -enablesound -muteaudio -unattended -nosplash"
    if($audioRun.ExitCode -ne 0 -or !(Select-String -Path $audioLog -SimpleMatch 'Playback passed') -or (Select-String -Path $audioLog -Pattern 'Error:|Fatal error|Assertion failed')){throw "Ошибка проверки звука в $audioLog"}
    if(!(Select-String -Path $audioLog -SimpleMatch 'Firework audio passed')){
        throw "Не пройдена проверка звука фейерверков в $audioLog"
    }
    foreach($world in 0..4){
        if(!(Select-String -Path $audioLog -SimpleMatch "Snake voice passed world $world")){
            throw "Нет подтверждения звука существа в мире $world"
        }
    }
    Get-Content $audioLog | Select-String 'Audio transition passed|Snake voice passed|Firework audio passed|Playback passed'
}
