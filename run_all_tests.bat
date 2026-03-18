@echo off
@REM for %%D in ( disktest) do (
for %%D in ( triangle binom sort disktest) do (
    echo Processing %%D...
    cd %%D
    echo Asm %%D...
    ..\asm.exe %%D.asm memin.txt
    echo Sim %%D...
    ..\sim.exe memin.txt diskin.txt irq2in.txt memout.txt regout.txt trace.txt hwregtrace.txt cycles.txt leds.txt display7seg.txt diskout.txt monitor.txt monitor.yuv
    cd ..
)
echo All tests completed.
pause 