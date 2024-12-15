all:
	g++ -g ../src/Config.cpp ../src/Log.cpp ../src/HandlerManager.cpp ../src/WebSocketServer.cpp ../src/Player.cpp ../src/PlayerManager.cpp ../src/World.cpp ../proto/common.pb.cc ../proto/base.pb.cc -o server -std=c++17 -I../websocketpp -I/usr/include/event -levent -lprotobuf -lboost_system -lboost_thread -lpthread

clean:
	rm server
