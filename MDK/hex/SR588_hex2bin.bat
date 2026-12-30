echo on
cls
cd  %~dp0
del SR588_2kjm.bin
del SR588.bin
del SR588_ALL.bin
::生成boot bin
hex2bin.exe %~dp0boot\V2_Bootloader.hex 1000200

::生成app bin
hex2bin.exe %~dp0app\SR588.hex 1010000

::拷贝app bin
copy  %~dp0app\SR588.bin  %~dp0SR588.bin 

::合并boot与app
binJoin.exe %~dp0boot\V2_Bootloader.bin 1000200 %~dp0app\SR588.bin 1010000 SR588_ALL.bin