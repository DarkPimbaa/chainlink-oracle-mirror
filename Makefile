CXX := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -O3 -march=native -flto
LDFLAGS := -lssl -lcrypto -pthread

INCLUDES := -I./src -I./include

SRC_DIR := src
BUILD_DIR := build

SOURCES := $(SRC_DIR)/main.cpp \
           $(SRC_DIR)/exchanges/binance.cpp \
           $(SRC_DIR)/exchanges/coinbase.cpp \
           $(SRC_DIR)/exchanges/kraken.cpp \
           $(SRC_DIR)/exchanges/okx.cpp \
           $(SRC_DIR)/exchanges/bybit.cpp \
           $(SRC_DIR)/exchanges/bitstamp.cpp \
           $(SRC_DIR)/price/aggregator.cpp \
           $(SRC_DIR)/price/comparator.cpp \
           $(SRC_DIR)/polymarket/client.cpp

OBJECTS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SOURCES))

TARGET := chainlink_mirror

.PHONY: all clean debug

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(OBJECTS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

debug: CXXFLAGS := -std=c++20 -Wall -Wextra -g -O0 -DDEBUG
debug: clean $(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

$(BUILD_DIR)/main.o: $(SRC_DIR)/core/types.hpp $(SRC_DIR)/core/config.hpp $(SRC_DIR)/core/logger.hpp
$(BUILD_DIR)/exchanges/%.o: $(SRC_DIR)/exchanges/exchange_base.hpp $(SRC_DIR)/core/types.hpp
$(BUILD_DIR)/price/%.o: $(SRC_DIR)/core/types.hpp $(SRC_DIR)/core/config.hpp
$(BUILD_DIR)/polymarket/%.o: $(SRC_DIR)/core/types.hpp $(SRC_DIR)/core/config.hpp
