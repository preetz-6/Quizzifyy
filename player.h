#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include <vector>
#include "question.h"

class Player {
private:
    std::string name;
    int score;
    std::vector<Question> wrongQuestions;

public:
    Player();
    Player(const std::string& name);

    std::string getName() const;
    int getScore() const;
    void addScore(int points);
    
    void addWrongQuestion(const Question& q);
    const std::vector<Question>& getWrongQuestions() const;
    void clearWrongQuestions();

    void showResults(int totalQuestions) const;
};

#endif // PLAYER_H
