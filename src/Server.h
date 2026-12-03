#pragma once

#include <SFML/Network.hpp>
#include <thread>
#include <vector>
#include <iostream>
#include <mutex>
#include <memory>
#include "Board.h"

class Server
{
public:
	Server(std::shared_ptr<Board> _board);
	~Server();
	void init();
	void run();
	void listen(sf::TcpSocket& c_socket);
	void input(std::string str);
	void CheckplayerCount();
	void input(sf::Packet _packet);
	void relay(sf::Packet buffer, sf::TcpSocket& c_socket);

	int connection_size() { return connections.size(); };

	void setPlayerNum(int num) { player_num = num; };
	int getPlayerNum() { return player_num; };


	sf::Packet packData(std::string _string = "", sf::Vector2i _origin = { -1,-1 }, sf::Vector2i _destination = { -1,-1 }, int player_count = -1) const;
	void unpackData(sf::Packet _packet, std::string& _string, sf::Vector2i& _origin, sf::Vector2i& _destination, int& player_count);

	std::string getTextRecivedFromServer();

private:
	std::vector<std::thread> workers;
	std::vector<std::unique_ptr<sf::TcpSocket>> connections;

	std::unique_ptr<sf::TcpListener> listener;

	bool running = true;
	std::mutex mutex;

	std::shared_ptr<Board> board;

	textRecived text_recieved;
	int player_num = -1;
	int current_player_count = 0;

};
