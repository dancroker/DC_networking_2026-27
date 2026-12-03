#include "Server.h"

Server::Server(std::shared_ptr<Board> _board) : board(_board)
{
}

Server::~Server()
{
}

void Server::init()
{
	if(listener == nullptr)
	{
		listener = std::make_unique<sf::TcpListener>();
	}

	if(listener->listen(53000) != sf::Socket::Status::Done)
	{
		std::cout << "NO BIND LISTENER TO PORT 53000" << std::endl;
	}
}

void Server::run()
{
	//std::thread input_thread([&] {input();});
	//input_thread.detach();

	std::thread connections_thread([&] {
		while (running)
		{
			sf::TcpSocket& c_sock = *connections.emplace_back(std::make_unique<sf::TcpSocket>());
			if (listener->accept(c_sock) != sf::Socket::Status::Done)
			{
				connections.pop_back();
				std::cout << "Connection failed on server side" << std::endl;
				continue;
			}

			std::cout << "Client connected @ " << c_sock.getRemotePort() << std::endl;

			workers.emplace_back([&]
				{
					listen(c_sock);
					std::cout << "Dissconnect?!?" << std::endl;
					std::lock_guard<std::mutex> lck(mutex);

					for (int i = 0; i < connections.size(); i++)
					{
						if (connections[i]->getRemotePort() == c_sock.getRemotePort())
						{
							connections.erase(std::next(connections.begin(), i));
							break;
						}
					}
				});
		}
		});
	connections_thread.detach();
}

void Server::listen(sf::TcpSocket& c_socket)
{
	bool continue_receving = true;

	//char data[1028];
	sf::Packet packet;

	std::size_t recieved;

	while(continue_receving)
	{
		//sf::Socket::Status status = c_socket.receive(data, 1028, recieved);
		sf::Socket::Status status = c_socket.receive(packet);

		if(status == sf::Socket::Status::Disconnected)
		{
			continue_receving = false;
			std::cout << "dissconnected" << std::endl;
		}


		//if (recieved < 1028) { data[recieved] = '\0'; }
		relay(packet, c_socket);

		text_recieved.mutex.lock();

		std::string string;
		sf::Vector2i origin;
		sf::Vector2i destination;

		unpackData(packet, string, origin, destination, player_num);

		if (string.length() > 0)
		{
			std::cout << string << std::endl;
			text_recieved.text = string;
		}
		if (origin.x >= 0 && destination.x >= 0)
		{
			board->moveByCoords(origin, destination);
		}
		text_recieved.mutex.unlock();
	}
	c_socket.disconnect();
}

void Server::input(std::string str)
{
		//std::getline(std::cin, str);
		//std::cin.clear();

		sf::Packet packet;
		;

		std::lock_guard<std::mutex> lck(mutex);
		
		for(std::unique_ptr<sf::TcpSocket>& connection : connections)
		{
			packet = packData(str.data(), { -1,-1 }, { -1,-1 });
			connection->send(packet);
		}
}

void Server::CheckplayerCount()
{
	if(connection_size() != current_player_count)
	{
		int player = 0;
		player_num = player;
		for (std::unique_ptr<sf::TcpSocket>& connection : connections)
		{
			player++;
			sf::Packet packet = packData("", {-1,-1}, {-1,-1}, player);
			connection->send(packet);
		}
	}
}

void Server::input(sf::Packet _packet)
{

		sf::Packet packet;
		packet = _packet;

		std::lock_guard<std::mutex> lck(mutex);
		for (std::unique_ptr<sf::TcpSocket>& connection : connections)
		{
			connection->send(packet);
		}
}

void Server::relay(sf::Packet buffer, sf::TcpSocket& c_socket)
{
	//char* message = reinterpret_cast<char*>(buffer.data());
	std::string string;
	sf::Vector2i origin;
	sf::Vector2i destination;

	unpackData(buffer, string, origin, destination,player_num);


	std::lock_guard<std::mutex> lck(mutex);
	int player = 0;
	for (std::unique_ptr<sf::TcpSocket>& connection : connections)
	{
		
		if(connection->getRemotePort() != c_socket.getRemotePort())
		{
			player++;
			sf::Packet new_packet = packData(string, origin, destination);
			connection->send(new_packet);
			//connection->send(buffer, buffer.size());
		}
	}
}

sf::Packet Server::packData(std::string _string, sf::Vector2i _origin, sf::Vector2i _destination, int player_count) const
{
	sf::Packet packet;
	packet << _string << _origin.x << _origin.y << _destination.x << _destination.y << player_count;
	return packet;
}

void Server::unpackData(sf::Packet _packet, std::string& _string, sf::Vector2i& _origin, sf::Vector2i& _destination, int& player_count)
{
	_packet >> _string >> _origin.x >> _origin.y >> _destination.x >> _destination.y >> player_count;
}

std::string Server::getTextRecivedFromServer()
{
	std::string text;
	if (text_recieved.mutex.try_lock())
	{
		text = text_recieved.text;
		text_recieved.text = "";
		text_recieved.mutex.unlock();
	}
	else
	{
		text = "";
	}
	return text;
}
