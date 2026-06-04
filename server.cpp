#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <netdb.h>
#define SOCKET int
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
#define closesocket close
#endif

#include "api.h"
#include "utils.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>

// Helper to escape JSON strings
std::string escapeJSONString(const std::string& input) {
    std::string output = "";
    for (char c : input) {
        if (c == '"') output += "\\\"";
        else if (c == '\\') output += "\\\\";
        else if (c == '\n') output += "\\n";
        else if (c == '\r') output += "\\r";
        else if (c == '\t') output += "\\t";
        else output += c;
    }
    return output;
}

// Helper to convert Question vector to JSON string
std::string questionsToJSON(const std::vector<Question>& questions) {
    std::string json = "[";
    for (size_t i = 0; i < questions.size(); ++i) {
        const auto& q = questions[i];
        json += "{";
        json += "\"question\":\"" + escapeJSONString(q.text) + "\",";
        json += "\"optionA\":\"" + escapeJSONString(q.optionA) + "\",";
        json += "\"optionB\":\"" + escapeJSONString(q.optionB) + "\",";
        json += "\"optionC\":\"" + escapeJSONString(q.optionC) + "\",";
        json += "\"optionD\":\"" + escapeJSONString(q.optionD) + "\",";
        json += "\"correctOption\":\"" + std::string(1, q.correctOption) + "\",";
        json += "\"topic\":\"" + escapeJSONString(q.topic) + "\",";
        json += "\"difficulty\":\"" + escapeJSONString(q.difficulty) + "\",";
        json += "\"explanation\":\"" + escapeJSONString(q.explanation) + "\"";
        json += "}";
        if (i + 1 < questions.size()) {
            json += ",";
        }
    }
    json += "]";
    return json;
}

// Parse custom query parameter
std::string getQueryParam(const std::string& path, const std::string& key) {
    std::string search = key + "=";
    size_t pos = path.find(search);
    if (pos == std::string::npos) return "";

    size_t valStart = pos + search.length();
    size_t valEnd = path.length();
    for (size_t i = valStart; i < path.length(); ++i) {
        if (path[i] == '&' || path[i] == ' ' || path[i] == '?' || path[i] == '\r' || path[i] == '\n') {
            valEnd = i;
            break;
        }
    }
    return path.substr(valStart, valEnd - valStart);
}

// URL Decode helper
std::string urlDecode(const std::string& src) {
    std::string ret;
    char ch;
    int ii;
    for (size_t i = 0; i < src.length(); i++) {
        if (src[i] == '%') {
            if (i + 2 < src.length()) {
                std::string hex = src.substr(i + 1, 2);
                std::stringstream ss;
                ss << std::hex << hex;
                ss >> ii;
                ch = static_cast<char>(ii);
                ret += ch;
                i += 2;
            } else {
                ret += '%';
            }
        } else if (src[i] == '+') {
            ret += ' ';
        } else {
            ret += src[i];
        }
    }
    return ret;
}

// Serve a static file from disk
void serveFile(SOCKET clientSocket, const std::string& filePath, const std::string& contentType) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        std::string errBody = "File Not Found: " + filePath;
        std::string response = 
            "HTTP/1.1 404 Not Found\r\n"
            "Content-Type: text/plain\r\n"
            "Content-Length: " + std::to_string(errBody.length()) + "\r\n"
            "Connection: close\r\n\r\n" + 
            errBody;
        send(clientSocket, response.c_str(), (int)response.length(), 0);
        return;
    }
    
    std::ostringstream ss;
    ss << file.rdbuf();
    std::string fileContent = ss.str();
    
    std::string response = 
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: " + contentType + "\r\n"
        "Content-Length: " + std::to_string(fileContent.length()) + "\r\n"
        "Connection: close\r\n\r\n" + 
        fileContent;
        
    send(clientSocket, response.c_str(), (int)response.length(), 0);
}

// Serve a 404 response
void serve404(SOCKET clientSocket) {
    std::string body = "404 Not Found";
    std::string response = 
        "HTTP/1.1 404 Not Found\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: " + std::to_string(body.length()) + "\r\n"
        "Connection: close\r\n\r\n" + 
        body;
    send(clientSocket, response.c_str(), (int)response.length(), 0);
}

int main() {
    int iResult = 0;

#ifdef _WIN32
    // Initialize Winsock
    WSADATA wsaData;
    iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        std::cerr << "[Error] WSAStartup failed: " << iResult << "\n";
        return 1;
    }
#endif

    // Setup local TCP server configuration
    struct addrinfo* result = NULL;
    struct addrinfo hints;
    
    #ifdef _WIN32
    ZeroMemory(&hints, sizeof(hints));
    #else
    memset(&hints, 0, sizeof(hints));
    #endif
    
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;

    iResult = getaddrinfo(NULL, "8080", &hints, &result);
    if (iResult != 0) {
        std::cerr << "[Error] getaddrinfo failed: " << iResult << "\n";
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    SOCKET ListenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (ListenSocket == INVALID_SOCKET) {
        std::cerr << "[Error] socket failed\n";
        freeaddrinfo(result);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    // Set port reuse
    int optval = 1;
    setsockopt(ListenSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&optval, sizeof(optval));

    // Bind the server socket to port 8080
    iResult = bind(ListenSocket, result->ai_addr, (int)result->ai_addrlen);
    if (iResult == SOCKET_ERROR) {
        std::cerr << "[Error] bind failed. Port 8080 might already be in use.\n";
        freeaddrinfo(result);
        closesocket(ListenSocket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    freeaddrinfo(result);

    // Listen on socket
    iResult = listen(ListenSocket, SOMAXCONN);
    if (iResult == SOCKET_ERROR) {
        std::cerr << "[Error] listen failed\n";
        closesocket(ListenSocket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    std::cout << "========================================================\n";
    std::cout << "        QUIZZIFY WEB SERVER RUNNING ON PORT 8080       \n";
    std::cout << "            Access: http://localhost:8080               \n";
    std::cout << "========================================================\n\n";

    // Launch default web browser to the server path
    std::cout << "[System] Launching browser to http://localhost:8080...\n";
#ifdef _WIN32
    system("start http://localhost:8080");
#else
    // POSIX equivalents
    #if __APPLE__
    system("open http://localhost:8080");
    #else
    system("xdg-open http://localhost:8080");
    #endif
#endif

    // Server loop
    while (true) {
        SOCKET ClientSocket = accept(ListenSocket, NULL, NULL);
        if (ClientSocket == INVALID_SOCKET) {
            continue;
        }

        char recvbuf[4096];
        int recvbuflen = 4096;
        int bytesRecv = recv(ClientSocket, recvbuf, recvbuflen - 1, 0);
        
        if (bytesRecv > 0) {
            recvbuf[bytesRecv] = '\0';
            std::string request(recvbuf);
            
            size_t firstLineEnd = request.find("\r\n");
            if (firstLineEnd != std::string::npos) {
                std::string reqLine = request.substr(0, firstLineEnd);
                std::stringstream ss(reqLine);
                std::string method, path, protocol;
                ss >> method >> path >> protocol;
                
                // Build standard CORS headers
                std::string corsHeaders = 
                    "Access-Control-Allow-Origin: *\r\n"
                    "Access-Control-Allow-Methods: GET, OPTIONS\r\n"
                    "Access-Control-Allow-Headers: Content-Type\r\n";
                
                if (method == "OPTIONS") {
                    std::string httpResponse = 
                        "HTTP/1.1 204 No Content\r\n" + 
                        corsHeaders + 
                        "Connection: close\r\n\r\n";
                    send(ClientSocket, httpResponse.c_str(), (int)httpResponse.length(), 0);
                } else if (method == "GET") {
                    // Extract root path (ignore queries)
                    size_t queryPos = path.find('?');
                    std::string route = (queryPos == std::string::npos) ? path : path.substr(0, queryPos);
                    
                    if (route == "/" || route == "/index.html") {
                        serveFile(ClientSocket, "index.html", "text/html");
                    } else if (route == "/style.css") {
                        serveFile(ClientSocket, "style.css", "text/css");
                    } else if (route == "/script.js") {
                        serveFile(ClientSocket, "script.js", "application/javascript");
                    } else if (route == "/api/questions") {
                        std::string topicEncoded = getQueryParam(path, "topic");
                        std::string diffEncoded = getQueryParam(path, "difficulty");
                        
                        std::string topic = urlDecode(topicEncoded);
                        std::string diff = urlDecode(diffEncoded);
                        
                        std::cout << "[API] Request questions -> Topic: \"" << topic 
                                  << "\", Difficulty: \"" << diff << "\"\n";
                        
                        APIClient client;
                        std::vector<Question> questions = client.getQuestions(topic, diff, 5);
                        
                        std::string jsonResponse = questionsToJSON(questions);
                        
                        std::string httpResponse = 
                            "HTTP/1.1 200 OK\r\n"
                            "Content-Type: application/json\r\n" +
                            corsHeaders +
                            "Content-Length: " + std::to_string(jsonResponse.length()) + "\r\n"
                            "Connection: close\r\n\r\n" + 
                            jsonResponse;
                        
                        send(ClientSocket, httpResponse.c_str(), (int)httpResponse.length(), 0);
                    } else {
                        serve404(ClientSocket);
                    }
                } else {
                    serve404(ClientSocket);
                }
            }
        }
        closesocket(ClientSocket);
    }

    // Cleanup (unreachable here, but standard socket practice)
    closesocket(ListenSocket);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
