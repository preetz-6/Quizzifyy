#include "player.h"
#include <iostream>
#include <iomanip>

Player::Player() : name("Anonymous"), score(0) {}

Player::Player(const std::string& playerName) : name(playerName), score(0) {}

std::string Player::getName() const {
    return name;
}

int Player::getScore() const {
    return score;
}

void Player::addScore(int points) {
    score += points;
}

void Player::addWrongQuestion(const Question& q) {
    wrongQuestions.push_back(q);
}

const std::vector<Question>& Player::getWrongQuestions() const {
    return wrongQuestions;
}

void Player::clearWrongQuestions() {
    wrongQuestions.clear();
}

void Player::showResults(int totalQuestions) const {
    std::cout << "\n============================================\n";
    std::cout << "                 RESULTS                    \n";
    std::cout << "============================================\n";
    std::cout << " Player Name: " << name << "\n";
    std::cout << " Score:       " << score << " / " << totalQuestions << "\n";
    
    double percentage = 0.0;
    if (totalQuestions > 0) {
        percentage = (static_cast<double>(score) / totalQuestions) * 100.0;
    }
    
    std::cout << " Percentage:  " << std::fixed << std::setprecision(2) << percentage << "%\n";
    
    std::string grade;
    if (percentage >= 90.0) grade = "A+ (Excellent!)";
    else if (percentage >= 80.0) grade = "A (Great job!)";
    else if (percentage >= 70.0) grade = "B (Good effort!)";
    else if (percentage >= 60.0) grade = "C (Pass)";
    else if (percentage >= 50.0) grade = "D (Need improvement)";
    else grade = "F (Keep practicing!)";
    
    std::cout << " Grade:       " << grade << "\n";
    std::cout << "============================================\n";
}
