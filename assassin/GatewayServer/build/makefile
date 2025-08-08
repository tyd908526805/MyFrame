# 编译器和编译选项
CXX = g++
CXXFLAGS = -g -std=c++17 -I../../websocketpp -I/usr/include/event -I../../lib -Wall
LDFLAGS = -L../../lib -Wl,-rpath,../../lib -levent -lprotobuf -lboost_system -lboost_thread -pthread -lssl -lcrypto -lhiredis

# 源文件和目标文件
SRC_DIR = ../src
PROTO_DIR = ../proto

SRCS = $(wildcard $(SRC_DIR)/*.cpp $(PROTO_DIR)/*.pb.cc)
OBJS = $(patsubst %.cpp,%.o,$(notdir $(SRCS)))
OBJS := $(patsubst %.pb.cc,%.o,$(OBJS))

# 目标可执行文件
TARGET = GateServer

# ANSI 颜色代码
RESET = \033[0m
GREEN = \033[1;32m
YELLOW = \033[1;33m
CYAN = \033[1;36m
BLUE = \033[1;34m
MAGENTA = \033[1;35m
RED = \033[1;31m

# 计算总任务数
TOTAL_TASKS := $(words $(OBJS))
CURRENT_TASK = 0

# 动态显示进度条的函数（带颜色）
define show-progress
	$(eval CURRENT_TASK=$(shell echo $$(($(CURRENT_TASK) + 1))))
	@printf "$(YELLOW)[%3d%%]$(RESET) $(CYAN)Compiling$(RESET) $(MAGENTA)%s$(RESET)\n" $$((100 * $(CURRENT_TASK) / $(TOTAL_TASKS))) $<
endef

# 编译规则
%.o: $(PROTO_DIR)/%.pb.cc
	$(call show-progress)
	@$(CXX) $(CXXFLAGS) -c $< -o $@

%.o: $(SRC_DIR)/%.cpp
	$(call show-progress)
	@$(CXX) $(CXXFLAGS) -c $< -o $@

# 链接生成可执行文件
$(TARGET): $(OBJS)
	@echo "$(GREEN)[100%]$(RESET) $(CYAN)Linking$(RESET) $(MAGENTA)$@$(RESET)"
	@$(CXX) -o $@ $^ $(LDFLAGS)
	@echo "$(GREEN)[100%] Build complete.$(RESET)"

# 清理规则
clean:
	@echo "$(RED)[Cleaning]$(RESET)"
	@rm -rf *.o $(TARGET)

# 自动生成依赖文件
depend: $(SRCS)
	@echo "$(BLUE)[Generating dependencies]$(RESET)"
	@$(CXX) $(CXXFLAGS) -MM $^ > .depend

-include .depend

# 默认目标
all: $(TARGET)
