#include <iostream>
#include <cstring>
#include <arpa/inet.h>
#include <unistd.h>
#include <fstream>
#include <vector>
#include <random>
#include <unordered_set>
#include <algorithm>
#include <map>
#include <chrono>

const int PORT = 7777;
const int BUFFER_SIZE = 1024;

unsigned int sequenceNumber = 0;
std::unordered_set<std::string> linesSent;
std::map<std::pair<int, std::string>, int> allLines;
std::map<std::string, int> fileLineSizes;
std::map<std::string, int> finalfileLineSizes;

char buffer[BUFFER_SIZE];

struct FileLine {
	int fileNum;
	int lineNum;
	std::string cont;
};

std::map<std::pair<int, std::string>, int> readFileLines(
		const std::string &filename, int fileNum) {
	std::map<std::pair<int, std::string>, int> lines;
	std::ifstream file(filename);

	if (file.is_open()) {
		std::string line;
		int lineNum = 0;

		while (std::getline(file, line)) {
			lineNum++;
			std::pair<int, std::string> key = { fileNum, line };
			lines[key] = lineNum;
		}

		file.close();
	} else {
		std::cerr << "Unable to open the file: " << filename << std::endl;
	}

	return lines;
}

std::vector<std::string> readFile(const std::string &fileName) {
	std::vector<std::string> lines;
	std::ifstream file(fileName);

	if (!file.is_open()) {
		std::cerr << "Error in opening the file: " << fileName << std::endl;
		return lines;
	}

	std::string line;
	while (std::getline(file, line)) {
		lines.push_back(line);
	}

	return lines;
}

int main() {
	int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
	if (sockfd < 0) {
		perror("Error opening socket");
		return 1;
	}

	struct sockaddr_in serverAddr;
	memset(&serverAddr, 0, sizeof(serverAddr));

	serverAddr.sin_family = AF_INET;
	serverAddr.sin_port = htons(PORT);

	char ipAddress[16];
	std::cout << "Enter the IP address of the server: ";
	std::cin >> ipAddress;

	if (inet_pton(AF_INET, ipAddress, &(serverAddr.sin_addr)) <= 0) {
		perror("Invalid IP address");
		close(sockfd);
		return 1;
	}

	// Define a timeout value for packet retransmission
	struct timeval timeout;
	timeout.tv_usec = 0;
	if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (char*) &timeout,
			sizeof(timeout)) < 0) {
		perror("Error setting socket options");
		close(sockfd);
		return 1;
	}

	std::vector<std::string> fileNames = { "file1.txt", "file2.txt",
			"file3.txt", "file4.txt", "file5.txt", "file6.txt", "file7.txt",
			"file8.txt", "file9.txt", "file10.txt" };

	for (int i = 0; i < fileNames.size(); i++) {
		std::string filename = fileNames[i];
		auto lines = readFileLines(filename, i + 1);

		// Merge lines into allLines
		allLines.insert(lines.begin(), lines.end());
	}

	for (int i = 1; i <= fileNames.size(); i++) {
		std::string filename = "file" + std::to_string(i) + ".txt";
		std::ifstream file(filename);
		if (file.is_open()) {
			int lineCount = 0;
			std::string line;
			while (std::getline(file, line)) {
				++lineCount;
			}
			file.close();
			fileLineSizes[filename] = lineCount;
		} else {
			std::cerr << "Unable to open file: " << filename << std::endl;
		}
	}

	std::random_device rd;
	std::mt19937 gen(rd());

	std::shuffle(fileNames.begin(), fileNames.end(), gen);

	std::uniform_int_distribution<> lineDist(1, 3);

	for (const std::string &selectedFileName : fileNames) {
		std::vector<std::string> lines = readFile(selectedFileName);

		if (lines.size() > 0) {
			std::unordered_set<std::string> linesSent;

			int lnNum = 0;

			for (int lineNumber = 1; lineNumber <= lineDist(gen);
					++lineNumber) {

				std::string fileSub;

				if (selectedFileName.find("10") != std::string::npos) {
					fileSub = selectedFileName.substr(4, 2);
				} else {
					fileSub = selectedFileName.substr(4, 1);
				}

				//compare 2 maps to retrieve the lines that are already processed.
				std::pair<int, std::string> keyToCompare = { std::stoi(fileSub),
						lines[lineNumber - 1] };
				auto found = allLines.find(keyToCompare);

				int linNum = 0;

				if (found != allLines.end()) {
					linNum = found->second;
				} else {
					std::cout << "Key not found" << std::endl;
				}

				std::string lineWithSeqNum = std::to_string(sequenceNumber++)
						+ ":" + fileSub + ":" + std::to_string(linNum) + ":"
						+ lines[lineNumber - 1];

				const char *lineToSend = lineWithSeqNum.c_str();

				ssize_t bytesSent = sendto(sockfd, lineToSend,
						strlen(lineToSend), 0, (struct sockaddr*) &serverAddr,
						sizeof(serverAddr));

				//Try 3 times incase of no "ACK" received from the server.
				if (bytesSent < 0) {
					ssize_t bytesSent = sendto(sockfd, lineToSend,
							strlen(lineToSend), 0,
							(struct sockaddr*) &serverAddr, sizeof(serverAddr));
					if (bytesSent < 0) {
						ssize_t bytesSent = sendto(sockfd, lineToSend,
								strlen(lineToSend), 0,
								(struct sockaddr*) &serverAddr,
								sizeof(serverAddr));

						if (bytesSent < 0) {
							perror("Error sending data");
							close(sockfd);
							return 1;
						}
					}

				}

				linesSent.insert(lineWithSeqNum);

				std::cout << "Sent: " << selectedFileName << " Line: "
						<< lineNumber << std::endl;

				socklen_t serverLen = sizeof(serverAddr);
				ssize_t bytesRead = recvfrom(sockfd, buffer, BUFFER_SIZE, 0,
						(struct sockaddr*) &serverAddr, &serverLen);
				if (bytesRead < 0) {
					perror("Error receiving acknowledgment");
					close(sockfd);
					return 1;
				}
				lnNum++;
			}
			std::string file(selectedFileName);
			finalfileLineSizes[file] = lnNum;
		}
	}

	// Send the second batch of lines
	for (auto it = finalfileLineSizes.begin(); it != finalfileLineSizes.end();
			++it) {
		const std::string &key = it->first;
		int finalFileSize = it->second;

		if (fileLineSizes.find(key) != fileLineSizes.end()) {
			int fileSize = fileLineSizes[key];

			if (fileSize != finalFileSize) {
				std::vector<std::string> lines = readFile(key);
				int key1 = finalFileSize;
				if (lines.size() > 0) {
					std::unordered_set<std::string> linesSent;

					for (int lineNumber = finalFileSize + 1;
							lineNumber <= lineDist(gen); ++lineNumber) {

						key1 = lineNumber;
						std::string fileSub;

						if (key.find("10") != std::string::npos) {
							fileSub = key.substr(4, 2);
						} else {
							fileSub = key.substr(4, 1);
						}

						// Compare keys and retrieve value
						std::pair<int, std::string> keyToCompare = { std::stoi(
								fileSub), lines[lineNumber - 1] };
						auto found = allLines.find(keyToCompare);

						int linNum = 0;

						if (found != allLines.end()) {
							linNum = found->second;
						} else {
							//key not found
							//std::cout << "Key not found" << std::endl;
						}

						std::string lineWithSeqNum = std::to_string(
								sequenceNumber++) + ":" + fileSub + ":"
								+ std::to_string(linNum) + ":"
								+ lines[lineNumber - 1];

						const char *lineToSend = lineWithSeqNum.c_str();

						ssize_t bytesSent = sendto(sockfd, lineToSend,
								strlen(lineToSend), 0,
								(struct sockaddr*) &serverAddr,
								sizeof(serverAddr));
						if (bytesSent < 0) {
							ssize_t bytesSent = sendto(sockfd, lineToSend,
									strlen(lineToSend), 0,
									(struct sockaddr*) &serverAddr,
									sizeof(serverAddr));
							if (bytesSent < 0) {
								ssize_t bytesSent = sendto(sockfd, lineToSend,
										strlen(lineToSend), 0,
										(struct sockaddr*) &serverAddr,
										sizeof(serverAddr));

								if (bytesSent < 0) {
									perror("Error sending data");
									close(sockfd);
									return 1;
								}
							}

						}

						linesSent.insert(lineWithSeqNum);

						std::cout << "Sent: " << key << " Line: " << lineNumber
								<< std::endl;

						socklen_t serverLen = sizeof(serverAddr);
						ssize_t bytesRead = recvfrom(sockfd, buffer,
								BUFFER_SIZE, 0, (struct sockaddr*) &serverAddr,
								&serverLen);
						if (bytesRead < 0) {
							perror("Error receiving acknowledgment");
							close(sockfd);
							return 1;
						}
					}
				}

				std::string file(key);
				finalfileLineSizes[file] = key1;

			} else {
				std::cout << "Line " << key << " sizes match." << std::endl;
			}
		} else {
			std::cout << "Line " << key << " not found in fileLineSizes."
					<< std::endl;
		}
	}

	// Send the third batch of lines
	for (auto it = finalfileLineSizes.begin(); it != finalfileLineSizes.end();
			++it) {
		const std::string &key = it->first;
		int finalFileSize = it->second;

		if (fileLineSizes.find(key) != fileLineSizes.end()) {
			int fileSize = fileLineSizes[key];

			if (fileSize != finalFileSize) {

				std::vector<std::string> lines = readFile(key);
				int key2 = finalFileSize;
				if (lines.size() > 0) {
					std::unordered_set<std::string> linesSent;

					for (int lineNumber = finalFileSize + 1;
							lineNumber <= lines.size(); ++lineNumber) {

						key2 = lineNumber;
						std::string fileSub;

						if (key.find("10") != std::string::npos) {
							fileSub = key.substr(4, 2);
						} else {
							fileSub = key.substr(4, 1);
						}

						// Compare keys and retrieve value
						std::pair<int, std::string> keyToCompare = { std::stoi(
								fileSub), lines[lineNumber - 1] };
						auto found = allLines.find(keyToCompare);

						int linNum = 0;

						if (found != allLines.end()) {
							linNum = found->second;
						} else {
							//key not found
							//std::cout << "Key not found" << std::endl;
						}

						std::string lineWithSeqNum = std::to_string(
								sequenceNumber++) + ":" + fileSub + ":"
								+ std::to_string(linNum) + ":"
								+ lines[lineNumber - 1];

						const char *lineToSend = lineWithSeqNum.c_str();

						ssize_t bytesSent = sendto(sockfd, lineToSend,
								strlen(lineToSend), 0,
								(struct sockaddr*) &serverAddr,
								sizeof(serverAddr));
						if (bytesSent < 0) {
							ssize_t bytesSent = sendto(sockfd, lineToSend,
									strlen(lineToSend), 0,
									(struct sockaddr*) &serverAddr,
									sizeof(serverAddr));
							if (bytesSent < 0) {
								ssize_t bytesSent = sendto(sockfd, lineToSend,
										strlen(lineToSend), 0,
										(struct sockaddr*) &serverAddr,
										sizeof(serverAddr));

								if (bytesSent < 0) {
									perror("Error sending data");
									close(sockfd);
									return 1;
								}
							}

						}

						linesSent.insert(lineWithSeqNum);

						std::cout << "Sent: " << key << " Line: " << lineNumber
								<< std::endl;

						socklen_t serverLen = sizeof(serverAddr);
						ssize_t bytesRead = recvfrom(sockfd, buffer,
								BUFFER_SIZE, 0, (struct sockaddr*) &serverAddr,
								&serverLen);
						if (bytesRead < 0) {
							perror("Error receiving acknowledgment");
							close(sockfd);
							return 1;
						}
					}
				}

				std::string file(key);
				finalfileLineSizes[file] = key2;

			} else {
				std::cout << "Line " << key << " sizes match." << std::endl;
			}
		} else {
			std::cout << "Line " << key << " not found in fileLineSizes."
					<< std::endl;
		}
	}

	// Print the final map
	for (const auto &entry : finalfileLineSizes) {
		std::cout << entry.first << " has " << entry.second << " lines."
				<< std::endl;
	}

	//send END message to the server
	const char *endMessage = "END_OF_TRANSMISSION";
	ssize_t bytesSent = sendto(sockfd, endMessage, strlen(endMessage), 0,
			(struct sockaddr*) &serverAddr, sizeof(serverAddr));
	if (bytesSent < 0) {
		perror("Error sending end message");
	}

	//Receive the concatenated file from the server
	std::ofstream receivedFile("received_file.txt");
	while (true) {
		socklen_t serverLen = sizeof(serverAddr);
		ssize_t bytesRead = recvfrom(sockfd, buffer, BUFFER_SIZE, 0,
				(struct sockaddr*) &serverAddr, &serverLen);
		if (bytesRead < 0) {
			perror("Error receiving data");
			close(sockfd);
			return 1;
		} else if (bytesRead == 0) {
			break;
		}

		buffer[bytesRead] = '\0';
		receivedFile << buffer;
	}

	const char *acknowledgment = "ACK";
	ssize_t bytesSentAck = sendto(sockfd, acknowledgment,
			strlen(acknowledgment), 0, (struct sockaddr*) &serverAddr,
			sizeof(serverAddr));
	if (bytesSentAck < 0) {
		perror("Error sending acknowledgment");
	}

	receivedFile.close();

	close(sockfd);

	return 0;

}
