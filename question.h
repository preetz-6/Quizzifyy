#ifndef QUESTION_H
#define QUESTION_H

#include <string>

struct Question {
    std::string text;
    std::string optionA;
    std::string optionB;
    std::string optionC;
    std::string optionD;
    char correctOption; // 'A', 'B', 'C', or 'D'
    std::string topic;
    std::string difficulty;
    std::string explanation;
};

#endif // QUESTION_H
