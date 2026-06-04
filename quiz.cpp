#include "quiz.h"
#include "utils.h"
#include <iostream>
#include <limits>

Quiz::Quiz() : player(), apiClient() {}

void Quiz::start() {
    welcomeScreen();
    
    std::string topic = chooseTopic();
    std::string difficulty = chooseDifficulty();
    
    // Fetch 5 questions from the API
    questions = apiClient.getQuestions(topic, difficulty, 5);
    
    if (questions.empty()) {
        std::cout << "\n[System] Could not load questions. Exiting quiz. Please check your API key and connection.\n";
        return;
    }
    
    runQuizLoop();
    
    player.showResults(questions.size());
    
    // Check if there are wrong questions for the revision round
    if (!player.getWrongQuestions().empty()) {
        char choice;
        std::cout << "\nWould you like to try the Revision Round to replay your wrong questions? (Y/N): ";
        std::cin >> choice;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        if (std::toupper(choice) == 'Y') {
            replayWrongOnes();
        }
    }
    
    std::cout << "\n============================================\n";
    std::cout << " Thank you for playing Quizzify, " << player.getName() << "!\n";
    std::cout << " Goodbye!\n";
    std::cout << "============================================\n";
}

void Quiz::welcomeScreen() {
    std::cout << "============================================\n";
    std::cout << "           WELCOME TO QUIZZIFY!             \n";
    std::cout << "   An AI-Powered C++ Custom Quiz Console   \n";
    std::cout << "============================================\n\n";
    
    std::string name;
    std::cout << "Please enter your name: ";
    std::getline(std::cin, name);
    name = Utils::trim(name);
    if (name.empty()) {
        name = "Player";
    }
    player = Player(name);
    
    std::cout << "\nHello, " << player.getName() << "! Get ready to test your knowledge.\n";
}

std::string Quiz::chooseTopic() {
    std::cout << "\nChoose a Quiz Topic:\n";
    std::cout << "1. Object-Oriented Programming (OOP)\n";
    std::cout << "2. Sorting Algorithms\n";
    std::cout << "3. Tree Data Structures\n";
    std::cout << "4. C++ Basics\n";
    std::cout << "5. Custom (Type your own topic)\n";
    std::cout << "Select option (1-5): ";
    
    int choice;
    std::string topic = "";
    while (!(std::cin >> choice) || choice < 1 || choice > 5) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Please enter 1-5: ";
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    
    if (choice == 1) topic = "Object-Oriented Programming";
    else if (choice == 2) topic = "Sorting Algorithms";
    else if (choice == 3) topic = "Tree Data Structures";
    else if (choice == 4) topic = "C++ Basics";
    else {
        std::cout << "Enter custom topic: ";
        std::getline(std::cin, topic);
        topic = Utils::trim(topic);
        if (topic.empty()) topic = "General Knowledge";
    }
    
    return topic;
}

std::string Quiz::chooseDifficulty() {
    std::cout << "\nChoose Difficulty Level:\n";
    std::cout << "1. Easy\n";
    std::cout << "2. Medium\n";
    std::cout << "3. Hard\n";
    std::cout << "Select option (1-3): ";
    
    int choice;
    std::string difficulty = "";
    while (!(std::cin >> choice) || choice < 1 || choice > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Please enter 1-3: ";
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    
    if (choice == 1) difficulty = "Easy";
    else if (choice == 2) difficulty = "Medium";
    else difficulty = "Hard";
    
    return difficulty;
}

bool Quiz::askQuestion(const Question& q, int index, int total) {
    std::cout << "\n--------------------------------------------\n";
    std::cout << "Question " << index << " of " << total << " [" << q.difficulty << "]\n";
    std::cout << "--------------------------------------------\n";
    std::cout << q.text << "\n\n";
    std::cout << "  A) " << q.optionA << "\n";
    std::cout << "  B) " << q.optionB << "\n";
    std::cout << "  C) " << q.optionC << "\n";
    std::cout << "  D) " << q.optionD << "\n\n";
    
    std::string userInput;
    char ans = ' ';
    while (true) {
        std::cout << "Your answer (A/B/C/D): ";
        std::getline(std::cin, userInput);
        userInput = Utils::toUpper(Utils::trim(userInput));
        
        if (!userInput.empty()) {
            ans = userInput[0];
            if (ans == 'A' || ans == 'B' || ans == 'C' || ans == 'D') {
                break;
            }
        }
        std::cout << "Invalid option. Please enter A, B, C, or D.\n";
    }
    
    if (ans == q.correctOption) {
        std::cout << "\n>> CORRECT! Well done.\n";
        return true;
    } else {
        std::cout << "\n>> WRONG. The correct answer was: " << q.correctOption << "\n";
        return false;
    }
}

void Quiz::runQuizLoop() {
    std::cout << "\n============================================\n";
    std::cout << "             QUIZ START                     \n";
    std::cout << "============================================\n";
    
    int total = static_cast<int>(questions.size());
    for (int i = 0; i < total; ++i) {
        bool isCorrect = askQuestion(questions[i], i + 1, total);
        if (isCorrect) {
            player.addScore(1);
        } else {
            player.addWrongQuestion(questions[i]);
        }
    }
}

void Quiz::replayWrongOnes() {
    std::cout << "\n============================================\n";
    std::cout << "             REVISION ROUND                 \n";
    std::cout << "   Let's practice the ones you missed!     \n";
    std::cout << "============================================\n";
    
    // Copy the list of wrong questions so we can iterate them
    std::vector<Question> wrongList = player.getWrongQuestions();
    
    // Clear wrong questions in Player so we can populate them again if they miss them again
    player.clearWrongQuestions();
    
    int total = static_cast<int>(wrongList.size());
    int revisionCorrect = 0;
    
    for (int i = 0; i < total; ++i) {
        bool isCorrect = askQuestion(wrongList[i], i + 1, total);
        if (isCorrect) {
            revisionCorrect++;
        } else {
            // Keep them in wrong questions list if they miss again
            player.addWrongQuestion(wrongList[i]);
        }
    }
    
    std::cout << "\n============================================\n";
    std::cout << "         REVISION ROUND SUMMARY             \n";
    std::cout << "============================================\n";
    std::cout << " You got " << revisionCorrect << " out of " << total << " correct this time!\n";
    if (!player.getWrongQuestions().empty()) {
        std::cout << " You still have " << player.getWrongQuestions().size() << " question(s) to study.\n";
    } else {
        std::cout << " Amazing! You have mastered all questions!\n";
    }
    std::cout << "============================================\n";
}
