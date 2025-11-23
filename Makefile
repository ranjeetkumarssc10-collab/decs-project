CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -pthread
LIBS = -lmysqlclient -lssl -lcrypto
SRC = cache.cpp database.cpp

all: server client loadgen

server: server.cpp $(SRC) httplib.h
	$(CXX) $(CXXFLAGS) -o server server.cpp $(SRC) $(LIBS)

client: client.cpp httplib.h
	$(CXX) $(CXXFLAGS) -o client client.cpp $(LIBS)

loadgen: loadgen.cpp httplib.h
	$(CXX) $(CXXFLAGS) -o loadgen loadgen.cpp $(LIBS)

clean:
	rm -f server client loadgen *.o