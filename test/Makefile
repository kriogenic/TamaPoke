# Tests of the firmware logic on the PC (no board).
#   make        -> builds and runs
#   make FILTER=evolve  -> only the tests whose name contains "evolve"
CXX      ?= g++
CXXFLAGS ?= -DPGP_HOST_TEST -std=c++17 -O1 -g -Wall -Wextra -Wno-unused-parameter \
            -fno-omit-frame-pointer
LDFLAGS  ?=
SRC_DIR  := ..
BUILD    := build
BIN      := $(BUILD)/tamapoke_tests

SOURCES := main.cpp shim/shim.cpp test_pet.cpp test_dex.cpp test_i18n.cpp test_blit.cpp test_batcurve.cpp test_power.cpp \
           test_chess.cpp test_shake.cpp test_steps.cpp test_sport.cpp test_gym.cpp test_fun.cpp test_wifipick.cpp test_weather.cpp test_holiday.cpp test_stackchan.cpp test_walltime.cpp test_link.cpp test_friend.cpp test_mail.cpp test_guest.cpp test_voice.cpp test_pgp.cpp shim/tiny_aes.cpp $(SRC_DIR)/pet.cpp $(SRC_DIR)/i18n.cpp $(SRC_DIR)/chess.cpp \
           $(SRC_DIR)/weather.cpp $(SRC_DIR)/holiday.cpp $(SRC_DIR)/stackchan.cpp $(SRC_DIR)/walltime.cpp $(SRC_DIR)/linkproto.cpp $(SRC_DIR)/friendmsg.cpp $(SRC_DIR)/mail.cpp $(SRC_DIR)/guest.cpp \
           $(SRC_DIR)/pgp_cert.cpp $(SRC_DIR)/pgp_proto.cpp

# ArduinoJson (headers only): the library arduino-cli installs
ARDUINOJSON ?= $(firstword $(wildcard $(HOME)/Documents/Arduino/libraries/ArduinoJson/src \
                                      $(HOME)/Arduino/libraries/ArduinoJson/src))

.PHONY: all run clean asan
all: run

# the firmware headers too: dex.h is generated and without them the test
# binary went stale when regenerating it
HEADERS := $(wildcard $(SRC_DIR)/*.h)

$(BIN): $(SOURCES) $(HEADERS) ../tools/difficulty_sim.cpp framework.h shim/Arduino.h shim/Preferences.h
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I shim -I $(ARDUINOJSON) -o $@ $(SOURCES) $(LDFLAGS)

run: $(BIN)
	@./$(BIN) $(FILTER)

# the same suite under AddressSanitizer + UBSan: catches overflows and bad indices
asan: CXXFLAGS += -fsanitize=address,undefined -fno-sanitize-recover=all
asan: BIN := $(BUILD)/tamapoke_tests_asan
asan:
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I shim -I $(ARDUINOJSON) -o $(BUILD)/tamapoke_tests_asan $(SOURCES) $(LDFLAGS)
	@./$(BUILD)/tamapoke_tests_asan $(FILTER)

clean:
	rm -rf $(BUILD)
