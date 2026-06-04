#include "api.h"
#include "utils.h"
#include <iostream>
#include <sstream>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <stdexcept>

// Constructor that attempts to read the environment variable GEMINI_API_KEY or fall back to a hardcoded key placeholder
APIClient::APIClient() {
    // PLACE YOUR GEMINI API KEY HERE IF NOT SETTING VIA ENVIRONMENT VARIABLE:
    std::string hardcodedKey = "YOUR_API_KEY_HERE";

    char* envKey = std::getenv("GEMINI_API_KEY");
    if (envKey != nullptr) {
        apiKey = std::string(envKey);
    } else {
        apiKey = (hardcodedKey != "YOUR_API_KEY_HERE") ? hardcodedKey : "";
    }
}

APIClient::APIClient(const std::string& key) : apiKey(key) {
    if (apiKey.empty()) {
        std::string hardcodedKey = "YOUR_API_KEY_HERE";
        char* envKey = std::getenv("GEMINI_API_KEY");
        if (envKey != nullptr) {
            apiKey = std::string(envKey);
        } else {
            apiKey = (hardcodedKey != "YOUR_API_KEY_HERE") ? hardcodedKey : "";
        }
    }
}

// Main interface to fetch questions from the LLM
std::vector<Question> APIClient::getQuestions(const std::string& topic, const std::string& difficulty, int count) {
    if (apiKey.empty()) {
        std::cerr << "[Error] Gemini API Key is not set. Please supply it in the environment variable GEMINI_API_KEY or edit api.cpp to insert it.\n";
        return {};
    }

    std::string prompt = "Generate " + std::to_string(count) + " multiple choice questions on the topic '" 
                       + topic + "' at '" + difficulty + "' difficulty. "
                       + "Return a JSON array where each object represents a single question and has exactly these fields:\n"
                       + "  - \"question\": the text of the question\n"
                       + "  - \"optionA\": option A text\n"
                       + "  - \"optionB\": option B text\n"
                       + "  - \"optionC\": option C text\n"
                       + "  - \"optionD\": option D text\n"
                       + "  - \"correctOption\": correct option letter (either \"A\", \"B\", \"C\", or \"D\")\n"
                       + "  - \"explanation\": a brief 1-2 sentence explanation of why the correct answer is correct, with an interesting fact if possible\n"
                       + "Ensure the JSON is well-formed.";

    std::cout << "\n[System] Connecting to Gemini API to generate custom quiz questions...\n";
    std::string rawResponse = callGeminiAPI(prompt);

    if (rawResponse.empty()) {
        std::cerr << "[Error] Failed to get response from Gemini API.\n";
        return {};
    }

    return parseJSONResponse(rawResponse, topic, difficulty);
}

// Helper method to fetch the raw response from Gemini API via curl
std::string APIClient::callGeminiAPI(const std::string& prompt) {
    // Escape prompt for JSON body and safe execution in cmd.exe/curl
    std::string escapedPrompt = Utils::escapeQuotesForWindowsCmd(prompt);

    // Build the JSON payload for Gemini generateContent endpoint
    // We request content in application/json response format to force strict adherence.
    std::string payload = "{\"contents\": [{\"parts\": [{\"text\": \"" + escapedPrompt + "\"}]}], "
                          "\"generationConfig\": {\"responseMimeType\": \"application/json\"}}";

    std::string payloadFileName = "temp_payload.json";
    FILE* fpPayload = std::fopen(payloadFileName.c_str(), "w");
    if (!fpPayload) {
        std::cerr << "[Error] Failed to create temp payload file for cURL.\n";
        return "";
    }
    std::fputs(payload.c_str(), fpPayload);
    std::fclose(fpPayload);

    // Construct the curl command using Gemini's API endpoint
    std::string cmd = "curl -s -X POST \"https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent?key=" + apiKey + "\" "
                      "-H \"content-type: application/json\" "
                      "-d @" + payloadFileName;

    std::string rawOutput = "";
    char buffer[1024];

#ifdef _WIN32
    FILE* pipe = _popen(cmd.c_str(), "r");
#else
    FILE* pipe = popen(cmd.c_str(), "r");
#endif

    if (!pipe) {
        std::cerr << "[Error] Failed to execute cURL command.\n";
        std::remove(payloadFileName.c_str());
        return "";
    }

    // Read the output from popen pipe
    while (std::fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        rawOutput += buffer;
    }

#ifdef _WIN32
    _pclose(pipe);
#else
    pclose(pipe);
#endif

    // Clean up temporary payload file
    std::remove(payloadFileName.c_str());

    return rawOutput;
}

// Utility to parse single field value from simple JSON string
std::string APIClient::extractJSONValue(const std::string& json, const std::string& key, size_t startPos, size_t& endPosOut) {
    std::string targetKey = "\"" + key + "\"";
    size_t keyPos = json.find(targetKey, startPos);
    if (keyPos == std::string::npos) {
        endPosOut = startPos;
        return "";
    }

    // Find colon after key
    size_t colonPos = json.find(":", keyPos + targetKey.length());
    if (colonPos == std::string::npos) {
        endPosOut = keyPos;
        return "";
    }

    // Find start of the value
    size_t valStart = json.find_first_not_of(" \t\n\r", colonPos + 1);
    if (valStart == std::string::npos) {
        endPosOut = colonPos;
        return "";
    }

    if (json[valStart] == '"') {
        // It's a string value, find ending double quote (handling escaped quotes if any)
        size_t searchPos = valStart + 1;
        while (true) {
            size_t quotePos = json.find('"', searchPos);
            if (quotePos == std::string::npos) {
                endPosOut = valStart;
                return "";
            }
            // Check if it's escaped (guard against quotePos == 0)
            if (quotePos > 0 && json[quotePos - 1] == '\\') {
                searchPos = quotePos + 1;
            } else {
                endPosOut = quotePos + 1;
                // Return substring inside quotes
                std::string rawVal = json.substr(valStart + 1, quotePos - valStart - 1);
                
                // Unescape basic characters: \" -> " and \\ -> \ and \n -> newline
                std::string cleanVal = "";
                for (size_t i = 0; i < rawVal.length(); ++i) {
                    if (rawVal[i] == '\\' && i + 1 < rawVal.length()) {
                        if (rawVal[i+1] == '"') {
                            cleanVal += '"';
                            i++;
                        } else if (rawVal[i+1] == '\\') {
                            cleanVal += '\\';
                            i++;
                        } else if (rawVal[i+1] == 'n') {
                            cleanVal += '\n';
                            i++;
                        } else {
                            cleanVal += rawVal[i];
                        }
                    } else {
                        cleanVal += rawVal[i];
                    }
                }
                return cleanVal;
            }
        }
    } else {
        // It's a boolean, number, or null (non-string value), read until comma or closing brace
        size_t valEnd = json.find_first_of(",}", valStart);
        if (valEnd == std::string::npos) {
            endPosOut = valStart;
            return "";
        }
        endPosOut = valEnd;
        return Utils::trim(json.substr(valStart, valEnd - valStart));
    }
}

// Parses a JSON response from the Gemini API manually without any external dependencies.
// The response structure contains a "text" field nested inside "candidates" -> "content" -> "parts".
std::vector<Question> APIClient::parseJSONResponse(const std::string& jsonResponse, const std::string& topic, const std::string& difficulty) {
    std::vector<Question> questions;

    // 1. First, we need to extract the "text" field content from the Gemini API response.
    size_t dummy;
    std::string modelText = extractJSONValue(jsonResponse, "text", 0, dummy);
    
    // Fallback: If "text" is empty or wasn't parsed properly, maybe the response is directly the JSON array
    // (e.g. if the api returns error or clean array directly)
    std::string jsonPayload = modelText.empty() ? jsonResponse : modelText;

    // Remove markdown json wrappers if the LLM added them in the text
    size_t markdownStart = jsonPayload.find("```json");
    if (markdownStart != std::string::npos) {
        size_t codeStart = markdownStart + 7;
        size_t markdownEnd = jsonPayload.find("```", codeStart);
        if (markdownEnd != std::string::npos) {
            jsonPayload = jsonPayload.substr(codeStart, markdownEnd - codeStart);
        } else {
            jsonPayload = jsonPayload.substr(codeStart);
        }
    } else {
        size_t plainMarkdownStart = jsonPayload.find("```");
        if (plainMarkdownStart != std::string::npos) {
            size_t codeStart = plainMarkdownStart + 3;
            size_t markdownEnd = jsonPayload.find("```", codeStart);
            if (markdownEnd != std::string::npos) {
                jsonPayload = jsonPayload.substr(codeStart, markdownEnd - codeStart);
            }
        }
    }

    jsonPayload = Utils::trim(jsonPayload);

    // Let's find each object inside the JSON array.
    // Each object starts with '{' and ends with '}'
    size_t currentPos = 0;
    while (true) {
        size_t objStart = jsonPayload.find('{', currentPos);
        if (objStart == std::string::npos) {
            break;
        }

        size_t objEnd = jsonPayload.find('}', objStart);
        if (objEnd == std::string::npos) {
            break;
        }

        std::string objJSON = jsonPayload.substr(objStart, objEnd - objStart + 1);
        currentPos = objEnd + 1;

        // Parse individual fields from the object JSON
        size_t temp;
        std::string qText = extractJSONValue(objJSON, "question", 0, temp);
        std::string oA = extractJSONValue(objJSON, "optionA", 0, temp);
        std::string oB = extractJSONValue(objJSON, "optionB", 0, temp);
        std::string oC = extractJSONValue(objJSON, "optionC", 0, temp);
        std::string oD = extractJSONValue(objJSON, "optionD", 0, temp);
        std::string correctStr = extractJSONValue(objJSON, "correctOption", 0, temp);

        // Trim parsed values
        qText = Utils::trim(qText);
        oA = Utils::trim(oA);
        oB = Utils::trim(oB);
        oC = Utils::trim(oC);
        oD = Utils::trim(oD);
        correctStr = Utils::toUpper(Utils::trim(correctStr));

        // Skip invalid/empty question entries
        if (qText.empty() || oA.empty() || oB.empty() || oC.empty() || oD.empty() || correctStr.empty()) {
            continue;
        }

        char correctChar = correctStr[0];
        if (correctChar != 'A' && correctChar != 'B' && correctChar != 'C' && correctChar != 'D') {
            // Check if correctOption contained full string or different format, try to search for correct letter
            if (correctStr.find('A') != std::string::npos) correctChar = 'A';
            else if (correctStr.find('B') != std::string::npos) correctChar = 'B';
            else if (correctStr.find('C') != std::string::npos) correctChar = 'C';
            else if (correctStr.find('D') != std::string::npos) correctChar = 'D';
            else continue; // Still couldn't resolve correct option
        }

        Question q;
        q.text = qText;
        q.optionA = oA;
        q.optionB = oB;
        q.optionC = oC;
        q.optionD = oD;
        q.correctOption = correctChar;
        q.topic = topic;
        q.difficulty = difficulty;

        // Parse optional explanation
        std::string explanation = extractJSONValue(objJSON, "explanation", 0, temp);
        q.explanation = Utils::trim(explanation);

        questions.push_back(q);
    }

    // Diagnostics/logging
    if (questions.empty()) {
        std::cerr << "[Error] Failed to parse any valid questions from the API response.\n";
        // If we received an API error, print the raw JSON to help debug
        if (jsonResponse.find("error") != std::string::npos) {
            std::cerr << "API Error details: " << jsonResponse << "\n";
        }
    } else {
        std::cout << "[System] Successfully parsed " << questions.size() << " questions.\n";
    }

    return questions;
}
