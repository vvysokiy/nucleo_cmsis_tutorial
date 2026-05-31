PROJECT_NAME=nucleo_cmsis_tutorial

build:
	cmake --build --preset Debug

flash_board:
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program build/Debug/${PROJECT_NAME}.elf verify reset exit"