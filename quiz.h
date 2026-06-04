#ifndef QUIZ_H
#define QUIZ_H

#include <vector>
#include "question.h"
#include "player.h"
#include "api.h"

class Quiz {
private:
    Player player;
    APIClient apiClient;
    std::vector<Question> questions;

    // Helper functions for various quiz phases
    void welcomeScreen();
    std::string chooseTopic();
    std::string chooseDifficulty();
    
    // Core question handling
    bool askQuestion(const Question& q, int index, int total);
    
    // Main loops
    void runQuizLoop();
    void replayWrongOnes();

public:
    Quiz();
    void start();
};

#endif // QUIZ_H
