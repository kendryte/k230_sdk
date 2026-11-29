MPP_BUILD_DIR ?= $(shell pwd)
FASTBOOT_BUILD_DIR=$(MPP_BUILD_DIR)/userapps/sample/fastboot_app
TRIPLE_CAMERA_BUILD_DIR=$(MPP_BUILD_DIR)/userapps/sample/sample_triple_camera_facedetect
SAMPLE_LVGL_BUILD_DIR=$(MPP_BUILD_DIR)/userapps/sample/sample_lvgl

all: sample_lvgl fastboot_app triple_camera other_samples

$(SAMPLE_LVGL_BUILD_DIR)/CMakeCache.txt: sample_lvgl/CMakeLists.txt
	@mkdir -p $(SAMPLE_LVGL_BUILD_DIR)
	@cmake -S sample_lvgl -B $(SAMPLE_LVGL_BUILD_DIR)

sample_lvgl: $(SAMPLE_LVGL_BUILD_DIR)/CMakeCache.txt
	@cmake --build $(SAMPLE_LVGL_BUILD_DIR) -j
	@cmake --install $(SAMPLE_LVGL_BUILD_DIR)

$(FASTBOOT_BUILD_DIR)/CMakeCache.txt: $(MPP_SRC_DIR)/userapps/sample/fastboot_app/CMakeLists.txt
	@mkdir -p $(FASTBOOT_BUILD_DIR)
	@cmake -S $(MPP_SRC_DIR)/userapps/sample/fastboot_app -B $(FASTBOOT_BUILD_DIR)

fastboot_app: $(FASTBOOT_BUILD_DIR)/CMakeCache.txt
	@cmake --build $(FASTBOOT_BUILD_DIR) -j
	@cmake --install $(FASTBOOT_BUILD_DIR)

$(TRIPLE_CAMERA_BUILD_DIR)/CMakeCache.txt: $(MPP_SRC_DIR)/userapps/sample/sample_triple_camera_facedetect/CMakeLists.txt
	@mkdir -p $(TRIPLE_CAMERA_BUILD_DIR)
	@cmake -S $(MPP_SRC_DIR)/userapps/sample/sample_triple_camera_facedetect -B $(TRIPLE_CAMERA_BUILD_DIR)

triple_camera: $(TRIPLE_CAMERA_BUILD_DIR)/CMakeCache.txt
	@cmake --build $(TRIPLE_CAMERA_BUILD_DIR) -j
	@cmake --install $(TRIPLE_CAMERA_BUILD_DIR)

other_samples:
	$(MAKE) -C tiger
	$(MAKE) -C sample_gpu_cube
	@cd sample_audio; make || exit 1
	@cd sample_dma; make || exit 1
	@cd sample_mmz; make || exit 1
	@cd sample_nonai_2d; make || exit 1
	@cd sample_csc; make || exit 1
	@cd sample_vb; make || exit 1
	@cd sample_vdec; make || exit 1
	@cd sample_venc; make || exit 1
	@cd sample_virtual_vio; make || exit 1
	@cd sample_vo; make || exit 1
	@cd sample_vdss; make || exit 1
	@cd sample_dpu; make || exit 1
	@cd sample_dma_bind; make || exit 1
	@cd sample_vicap; make || exit 1
	@cd sample_gpio; make || exit 1
	@cd sample_mcm; make || exit 1
	@cd sample_adc; make || exit 1
	@cd sample_dw200; make || exit 1
	@cd sample_log; make || exit 1
	@cd sample_cipher/sample_hash; make || exit 1
	@cd sample_cipher/sample_hwhash; make || exit 1
	@cd sample_cipher/sample_aes; make || exit 1
	@cd sample_cipher/sample_pufs; make || exit 1
	@cd sample_vdd_r; make || exit 1
	@cd sample_wdt; make || exit 1
	@cd sample_av; make || exit 1
	@cd sample_otp; make || exit 1
	@cd sample_ts; make || exit 1
	@cd sample_vdv; make || exit 1
	@cd sample_face_ae; make || exit 1
	@cd sample_face_detect; make || exit 1
	@cd sample_dpu_vicap; make || exit 1
	@cd sample_dpu_vo; make || exit 1
	@cd sample_pwm; make || exit 1
	@cd sample_pm; make || exit 1
	@cd sample_fft; make || exit 1
	@cd sample_canaan_uart_rx; make || exit 1
	@cd sample_canaan_uart_tx; make || exit 1
	@cd sample_sensor_otp; make || exit 1
	@cd sample_touch_ft5406; make || exit 1
	@cd sample_eeprom; make || exit 1
	@$(MAKE) -C sample_i2c_slave
	@cd sample_gpio_intc; make || exit 1
	@cd sample_hwtimer; make || exit 1

clean:
	@rm -f elf/*
	@rm -rf $(SAMPLE_LVGL_BUILD_DIR) $(FASTBOOT_BUILD_DIR) $(TRIPLE_CAMERA_BUILD_DIR)
	$(MAKE) -C tiger clean
	$(MAKE) -C sample_gpu_cube clean
	@cd sample_audio; make clean
	@cd sample_dma; make clean
	@cd sample_mmz; make clean
	@cd sample_nonai_2d; make clean
	@cd sample_csc; make clean
	@cd sample_vb; make clean
	@cd sample_vdec; make clean
	@cd sample_venc; make clean
	@cd sample_virtual_vio; make clean
	@cd sample_vo; make clean
	@cd sample_vdss; make clean
	@cd sample_dpu; make clean
	@cd sample_dma_bind; make clean
	@cd sample_vicap; make clean
	@cd sample_mcm; make clean
	@cd sample_gpio; make clean
	@cd sample_adc; make clean
	@cd sample_dw200; make clean
	@cd sample_log; make clean
	@cd sample_cipher/sample_hash; make clean
	@cd sample_cipher/sample_hwhash; make clean
	@cd sample_cipher/sample_aes; make clean
	@cd sample_cipher/sample_pufs; make clean
	@cd sample_vdd_r; make clean
	@cd sample_wdt; make clean
	@cd sample_av; make clean
	@cd sample_otp; make clean
	@cd sample_ts; make clean
	@cd sample_vdv; make clean
	@cd sample_face_ae; make clean
	@cd sample_face_detect; make clean
	@cd sample_dpu_vicap; make clean
	@cd sample_dpu_vo; make clean
	@cd sample_pwm; make clean
	@cd sample_pm; make clean
	@cd sample_fft; make clean
	@cd sample_canaan_uart_rx; make clean
	@cd sample_canaan_uart_tx; make clean
	@cd sample_touch_ft5406; make clean
	@cd sample_sensor_otp; make clean
	@cd sample_eeprom; make clean
	@$(MAKE) -C sample_i2c_slave clean
	@cd sample_gpio_intc; make clean
	@cd sample_hwtimer; make clean
