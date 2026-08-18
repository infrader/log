CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -fPIC -Iinclude
LDFLAGS = -pthread

TARGET_LIB = liblogger.so
TARGET_APP = logger_app

SRC_LIB = src/logger.cpp
SRC_APP = app/main.cpp

all: $(TARGET_LIB) $(TARGET_APP)

$(TARGET_LIB): $(SRC_LIB)
	$(CXX) $(CXXFLAGS) -shared -o $@ $^

$(TARGET_APP): $(SRC_APP) $(TARGET_LIB)
	$(CXX) $(CXXFLAGS) -o $@ $< -L. -llogger $(LDFLAGS)

clean:
	rm -f $(TARGET_LIB) $(TARGET_APP)

.PHONY: all clean