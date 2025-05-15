if($args.count -eq 0) {
	$id = 0
}
else {
	$id = $args[0]
}

$iteration = 0
while($True) {
    Write-Host "`n"
    Write-Host "--------[Iteration $($iteration)]--------"
    Write-Host "Waiting for next target device..." -NoNewLine
    do { 
        STM32_Programmer_CLI -c port=SWD index=$id | out-null
    } until ($LASTEXITCODE -eq "0")
    Write-Host "✅"	
    [console]::beep(1000, 150)

    Write-Host "Unlocking RDP..." -NoNewLine
    STM32_Programmer_CLI -c port=SWD index=$id -rdu | out-null
    if($LASTEXITCODE -ne "0") { 
        Write-Host "`n❌ RDP unlock failed."
        continue
    }
    Write-Host "✅"

    Write-Host "Erasing flash..." -NoNewLine
    STM32_Programmer_CLI -c port=SWD index=$id -e [0 14] | out-null
    if($LASTEXITCODE -ne "0") { 
        Write-Host "`n❌ Erase flash failed."
        continue
    }
    Write-Host "✅"

    Write-Host "Flashing program..." -NoNewLine
    STM32_Programmer_CLI -c port=SWD index=$id -w "./Ecoit-USCUV-G030F6.hex" 0x08000000 | out-null
    if($LASTEXITCODE -ne "0") { 
        Write-Host "`n❌ Flash program failed."
        continue
    }
    Write-Host "✅"

    Write-Host "Locking RDP..." -NoNewLine
    STM32_Programmer_CLI -c port=SWD index=$id -ob rdp=0xbb | out-null
    if($LASTEXITCODE -ne "0") { 
        Write-Host "`n❌ RDP lock failed."
        continue
    }
    Write-Host "✅"

    Write-Host "Program starting..." -NoNewLine
    STM32_Programmer_CLI -c port=SWD index=$id -s 0x08000000 | out-null
    if($LASTEXITCODE -ne "0") { 
        Write-Host "`n❌ Program start failed."
        continue
    }
    Write-Host "✅"

    Write-Host "✅✅ Flash Completed. Please disconnect."

	[console]::beep(1000, 50)
	[console]::beep(1200, 100)
        $iteration++
    
    do { 
        STM32_Programmer_CLI -c port=SWD index=$id | out-null
    } until ($LASTEXITCODE -ne "0")
    Write-Host "✅ Target disconnected."
    Start-Sleep 1
}
