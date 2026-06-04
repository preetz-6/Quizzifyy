#ifndef API_H
#define API_H

#include <string>
#include <vector>
#include "question.h"

class APIClient {
private:
    std::string apiKey;

    // Helper method to fetch the raw response from Gemini API via curl
    std::string callGeminiAPI(const std::string& prompt);

    // Parses a JSON string array of question objects manually
    std::vector<Question> parseJSONResponse(const std::string& jsonResponse, const std::string& topic, const std::string& difficulty);

    // Utility to parse single field value from simple JSON string
    std::string extractJSONValue(const std::string& json, const std::string& key, size_t startPos, size_t& endPosOut);

public:
    APIClient();
    APIClient(const std::string& key);

    // Main interface to fetch questions from the LLM
    std::vector<Question> getQuestions(const std::string& topic, const std::string& difficulty, int count = 5);
};

#endif // API_H
