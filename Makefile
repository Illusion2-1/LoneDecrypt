.DEFAULT_GOAL := help

# Machine-specific paths may be set here without changing the shared Makefile.
-include Makefile.local

PRESET ?= debug
ANDROID_PRESET ?= android-debug
ANDROID_PACKAGE ?= org.lonedecrypt.app
CMAKE ?= cmake
CTEST ?= ctest
ADB ?= adb
CMAKE_ARGS ?=

# CMake presets read these from the environment. Values from Makefile.local and
# command-line variable assignments work just like exported shell variables.
export QT_ANDROID_ROOT QT_HOST_PATH ANDROID_HOME ANDROID_SDK_ROOT JAVA_HOME

# An exported empty value makes Gradle resolve its cache to /wrapper/dists.
# Leave it unset to use Gradle's default, while preserving configured paths.
ifneq ($(strip $(GRADLE_USER_HOME)),)
export GRADLE_USER_HOME
else
unexport GRADLE_USER_HOME
endif

.PHONY: help configure build run test lint check release install clean
.PHONY: android-configure android-apk android-aab android-install android-run

help:
	@echo "make build / run / test / lint / check / install / clean [PRESET=debug|release]"
	@echo "make release                     Build desktop Release"
	@echo "make test PRESET=core             Test offline core without Qt"
	@echo "make android-apk                 Build Android debug APK"
	@echo "make android-aab ANDROID_PRESET=android-release"
	@echo "make android-install / android-run  Install / launch on an adb device"
	@echo "Set Android SDK, Qt and JDK paths in the environment or Makefile.local."

configure:
	"$(CMAKE)" --preset "$(PRESET)" $(CMAKE_ARGS)

build: configure
	"$(CMAKE)" --build --preset "$(PRESET)"

run: build
	"$(CMAKE)" --build --preset "$(PRESET)" --target run

test: build
	"$(CTEST)" --preset "$(PRESET)"

lint: build
	"$(CMAKE)" --build --preset "$(PRESET)" --target all_qmllint

check: test
	"$(CMAKE)" --build --preset "$(PRESET)" --target all_qmllint

release:
	$(MAKE) PRESET=release build

install: build
	"$(CMAKE)" --install "build/$(PRESET)"

clean:
	"$(CMAKE)" --build --preset "$(PRESET)" --target clean

android-configure:
	"$(CMAKE)" --preset "$(ANDROID_PRESET)" -DLONEDECRYPT_ANDROID_PACKAGE_NAME="$(ANDROID_PACKAGE)" $(CMAKE_ARGS)

android-apk: android-configure
	"$(CMAKE)" --build --preset "$(ANDROID_PRESET)" --target apk

android-aab: android-configure
	"$(CMAKE)" --build --preset "$(ANDROID_PRESET)" --target aab

android-install: android-apk
	"$(ADB)" install -r "build/$(ANDROID_PRESET)/android-build-LoneDecrypt/LoneDecrypt.apk"

android-run: android-install
	"$(ADB)" shell am start -n "$(ANDROID_PACKAGE)/org.qtproject.qt.android.bindings.QtActivity"
