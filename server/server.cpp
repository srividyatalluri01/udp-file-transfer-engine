#include <iostream>
#include <cstring>
#include <arpa/inet.h>
#include <unistd.h>
#include <fstream>
#include <unordered_map>
#include <vector>
#include <map>

const int PORT = 7777;
const int BUFFER_SIZE = 1024;

std::map<std::string, std::vector<std::string>> receivedData;
std::vector<std::pair<std::string, std::string>> receivedOrder;

struct LineInfo {
	int fileNum;
	int lineNum;
	std::string content;
};

bool compareLines(const LineInfo &line1, const LineInfo &line2) {
	if (line1.fileNum == line2.fileNum) {
		return line1.lineNum < line2.lineNum;
	}
	return line1.fileNum < line2.fileNum;
}

void sendFile(int sockfd, const std::string &fileName,
		const sockaddr_in &clientAddr) {
	std::ifstream file(fileName, std::ios::binary);
	if (file.is_open()) {
		char buffer[BUFFER_SIZE];
		while (!file.eof()) {
			file.read(buffer, BUFFER_SIZE);
			ssize_t bytesRead = file.gcount();
			if (bytesRead < 0) {
				perror("Error reading file");
				return;
			}
			if (bytesRead > 0) {
				ssize_t bytesSent = sendto(sockfd, buffer, bytesRead, 0,
						(const struct sockaddr*) &clientAddr,
						sizeof(clientAddr));
				if (bytesSent < 0) {
					ssize_t bytesSent = sendto(sockfd, buffer, bytesRead, 0,
							(const struct sockaddr*) &clientAddr,
							sizeof(clientAddr));
					if (bytesSent < 0) {
						ssize_t bytesSent = sendto(sockfd, buffer, bytesRead, 0,
								(const struct sockaddr*) &clientAddr,
								sizeof(clientAddr));

						if (bytesSent < 0) {
							perror("Error sending data");
							close(sockfd);
							return;
						}
					}

				}
			}
		}
		file.close();
		sendto(sockfd, "", 0, 0, (const struct sockaddr*) &clientAddr,
				sizeof(clientAddr));
	} else {
		std::cerr << "Error opening file: " << fileName << std::endl;
	}
}

int main() {
	int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
	if (sockfd < 0) {
		perror("Error opening socket");
		return 1;
	}

	struct sockaddr_in serverAddr, clientAddr;
	memset(&serverAddr, 0, sizeof(serverAddr));

	// Define a timeout value for packet retransmission
	struct timeval timeout;
	timeout.tv_sec = 120;
	timeout.tv_usec = 0;
	if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (char*) &timeout,
			sizeof(timeout)) < 0) {
		perror("Error setting socket options");
		close(sockfd);
		return 1;
	}

	serverAddr.sin_family = AF_INET;
	serverAddr.sin_port = htons(PORT);
	serverAddr.sin_addr.s_addr = INADDR_ANY;

	if (bind(sockfd, (struct sockaddr*) &serverAddr, sizeof(serverAddr)) < 0) {
		perror("Error binding");
		close(sockfd);
		return 1;
	}

	std::cout << "Server successfully bound to port " << PORT << std::endl;

	char buffer[BUFFER_SIZE];

	while (true) {
		socklen_t clientLen = sizeof(clientAddr);
		ssize_t bytesRead = recvfrom(sockfd, buffer, BUFFER_SIZE, 0,
				(struct sockaddr*) &clientAddr, &clientLen);
		if (bytesRead < 0) {
			perror("Error receiving data");
			close(sockfd);
			return 1;
		}

		buffer[bytesRead] = '\0';
		std::string receivedDataString(buffer);

		if (receivedDataString == "END_OF_TRANSMISSION") {
			break;
		}

		std::string fileName = receivedDataString.substr(0,
				receivedDataString.find(':'));
		std::string lineContent = receivedDataString.substr(
				receivedDataString.find(':') + 1);

		receivedOrder.push_back(std::make_pair(fileName, lineContent));

		receivedData[fileName].push_back(lineContent);

		std::cout << "Received: " << receivedDataString << std::endl;

		const char *acknowledgment = "ACK";
		ssize_t bytesSentAck = sendto(sockfd, acknowledgment,
				strlen(acknowledgment), 0, (struct sockaddr*) &clientAddr,
				sizeof(clientAddr));
		if (bytesSentAck < 0) {
			perror("Error sending acknowledgment");
			close(sockfd);
			return 1;
		}
	}

	std::ofstream concatenatedFile("concatenated_file.txt");
	for (const auto &entry : receivedOrder) {
		const std::string &fileName = entry.first;
		const std::string &line = entry.second;
		concatenatedFile << fileName << ":" << line << std::endl;
	}

	concatenatedFile.close();

	std::ifstream inputFile("concatenated_file.txt");
	std::vector<LineInfo> lines;

	if (inputFile.is_open()) {
		std::string line;
		while (std::getline(inputFile, line)) {
			LineInfo info;

			int fileNum, lineNum;
			char content[100];

			if (sscanf(line.c_str(), "%*d:%d:%d:%99[^\n]", &fileNum, &lineNum,
					content) == 3) {
				info.fileNum = fileNum;
				info.lineNum = lineNum;
				info.content = content;
			}

			lines.push_back(info);
		}
		inputFile.close();

		std::sort(lines.begin(), lines.end(), compareLines);

		std::ofstream outputFile("sorted_file.txt");
		if (outputFile.is_open()) {
			for (const LineInfo &line : lines) {
				outputFile << line.fileNum << ":" << line.lineNum << ":"
						<< line.content << "\n";
			}
			outputFile.close();
			std::cout
					<< "Lines sorted as per the original file structure and saved to 'sorted_file.txt'\n";
		} else {
			std::cerr << "Unable to open output file.\n";
		}
	} else {
		std::cerr << "Unable to open input file.\n";
	}

	sendFile(sockfd, "sorted_file.txt", clientAddr);

	char acknowledgment[BUFFER_SIZE];
	socklen_t clientLen = sizeof(clientAddr);
	ssize_t bytesReadAck = recvfrom(sockfd, acknowledgment, BUFFER_SIZE, 0,
			(struct sockaddr*) &clientAddr, &clientLen);
	if (bytesReadAck < 0) {
		perror("Error receiving acknowledgment");
	}

	close(sockfd);

	return 0;
}
