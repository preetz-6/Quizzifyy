// GLOBAL GAME STATE
let gameState = {
    playerName: 'Explorer',
    apiKey: '',
    topic: 'Object-Oriented Programming',
    difficulty: 'Easy',
    
    questions: [],
    currentQuestionIndex: 0,
    score: 0,
    wrongQuestions: [],
    
    isRevisionMode: false,
    originalQuestionCount: 0
};

// DOM ELEMENTS
const setupScreen = document.getElementById('setupScreen');
const quizScreen = document.getElementById('quizScreen');
const resultScreen = document.getElementById('resultScreen');

// Form elements
const playerNameInput = document.getElementById('playerName');
const topicCards = document.querySelectorAll('.topic-card');
const customTopicWrapper = document.getElementById('customTopicWrapper');
const customTopicVal = document.getElementById('customTopicVal');
const diffBtns = document.querySelectorAll('.diff-btn');
const startBtn = document.getElementById('startBtn');

// Quiz elements
const quizTopicTag = document.getElementById('quizTopicTag');
const questionCounter = document.getElementById('questionCounter');
const liveScoreTag = document.getElementById('liveScoreTag');
const progressBarFill = document.getElementById('progressBarFill');
const questionText = document.getElementById('questionText');
const optionsGrid = document.getElementById('optionsGrid');
const optionButtons = {
    A: document.getElementById('optionA'),
    B: document.getElementById('optionB'),
    C: document.getElementById('optionC'),
    D: document.getElementById('optionD')
};
const answerFeedback = document.getElementById('answerFeedback');
const nextBtn = document.getElementById('nextBtn');
const explanationPanel = document.getElementById('explanationPanel');
const explanationText = document.getElementById('explanationText');

// Results elements
const congratsMsg = document.getElementById('congratsMsg');
const scoreFraction = document.getElementById('scoreFraction');
const scorePercentage = document.getElementById('scorePercentage');
const scoreCircleFill = document.getElementById('scoreCircleFill');
const statCorrect = document.getElementById('statCorrect');
const statTotal = document.getElementById('statTotal');
const statAccuracy = document.getElementById('statAccuracy');
const revisionNotice = document.getElementById('revisionNotice');
const wrongCountText = document.getElementById('wrongCountText');
const revisionBtn = document.getElementById('revisionBtn');
const restartGameBtn = document.getElementById('restartGameBtn');
const reviewList = document.getElementById('reviewList');



// INITIALIZE APP
document.addEventListener('DOMContentLoaded', () => {
    loadCredentials();
    initSetupHandlers();
});

// LOAD SAVED CREDENTIALS
function loadCredentials() {
    const savedName = localStorage.getItem('quizzify_name');
    
    if (savedName) {
        playerNameInput.value = savedName;
        gameState.playerName = savedName;
    }
}

// SETUP HANDLERS
function initSetupHandlers() {

    // Topic Selection Card Click
    topicCards.forEach(card => {
        card.addEventListener('click', () => {
            topicCards.forEach(c => c.classList.remove('active'));
            card.classList.add('active');
            
            const selectedTopic = card.dataset.topic;
            gameState.topic = selectedTopic;
            
            if (selectedTopic === 'custom') {
                customTopicWrapper.classList.add('active');
                customTopicVal.focus();
            } else {
                customTopicWrapper.classList.remove('active');
            }
        });
    });

    // Difficulty Selection Click
    diffBtns.forEach(btn => {
        btn.addEventListener('click', () => {
            diffBtns.forEach(b => b.classList.remove('active'));
            btn.classList.add('active');
            gameState.difficulty = btn.dataset.diff;
        });
    });

    // Start Button Click
    startBtn.addEventListener('click', triggerStartQuiz);
    
    // Next Button Click
    nextBtn.addEventListener('click', handleNextQuestion);

    // Results buttons
    revisionBtn.addEventListener('click', startRevisionRound);
    restartGameBtn.addEventListener('click', resetToHome);
}

// FETCH QUESTIONS & START
async function triggerStartQuiz() {
    // 1. Gather & save form inputs
    const name = playerNameInput.value.trim() || 'Explorer';
    
    localStorage.setItem('quizzify_name', name);
    
    gameState.playerName = name;
    
    let topicToQuery = gameState.topic;
    if (gameState.topic === 'custom') {
        const customVal = customTopicVal.value.trim();
        if (!customVal) {
            alert('Please enter a custom topic!');
            customTopicVal.focus();
            return;
        }
        topicToQuery = customVal;
    }
    
    // Set loading UI
    startBtn.classList.add('loading');
    startBtn.disabled = true;
    
    try {
        // Send request to C++ Backend
        const url = `/api/questions?topic=${encodeURIComponent(topicToQuery)}&difficulty=${encodeURIComponent(gameState.difficulty)}`;
        const response = await fetch(url);
        
        if (!response.ok) {
            throw new Error(`HTTP error! status: ${response.status}`);
        }
        
        const data = await response.json();
        
        if (!data || data.length === 0) {
            throw new Error('No questions received. Check your Gemini API Key or Connection.');
        }
        
        // Save questions
        gameState.questions = data;
        gameState.originalQuestionCount = data.length;
        gameState.currentQuestionIndex = 0;
        gameState.score = 0;
        gameState.wrongQuestions = [];
        gameState.isRevisionMode = false;
        
        // Show Quiz Screen
        showScreen(quizScreen);
        renderActiveQuestion();
        
    } catch (err) {
        console.error(err);
        alert(`Failed to load quiz: ${err.message}`);
    } finally {
        startBtn.classList.remove('loading');
        startBtn.disabled = false;
    }
}

// SCREEN TOGGLE HELPER
function showScreen(screen) {
    setupScreen.classList.remove('active');
    quizScreen.classList.remove('active');
    resultScreen.classList.remove('active');
    
    screen.classList.add('active');
}

// RENDER ACTIVE QUESTION
function renderActiveQuestion() {
    const q = gameState.questions[gameState.currentQuestionIndex];
    const total = gameState.questions.length;
    const indexNum = gameState.currentQuestionIndex + 1;
    
    // Header updates
    quizTopicTag.textContent = q.topic || gameState.topic;
    questionCounter.textContent = `Question ${indexNum} of ${total}`;
    liveScoreTag.textContent = `Score: ${gameState.score}`;
    
    // Progress Bar
    const progressPercent = ((indexNum - 1) / total) * 100;
    progressBarFill.style.width = `${progressPercent}%`;
    
    // Question Text
    questionText.textContent = q.question;
    
    // Options
    renderOptionButton(optionButtons.A, 'A', q.optionA);
    renderOptionButton(optionButtons.B, 'B', q.optionB);
    renderOptionButton(optionButtons.C, 'C', q.optionC);
    renderOptionButton(optionButtons.D, 'D', q.optionD);
    
    // Reset feedback & controls
    answerFeedback.textContent = '';
    answerFeedback.className = 'feedback-msg';
    nextBtn.style.visibility = 'hidden';
    explanationPanel.classList.remove('active');
    explanationText.textContent = '';
}

function renderOptionButton(btn, letter, text) {
    btn.className = 'option-btn';
    btn.disabled = false;
    
    const letterSpan = btn.querySelector('.option-letter');
    const contentSpan = btn.querySelector('.option-content');
    const feedbackIcon = btn.querySelector('.option-feedback i');
    
    letterSpan.textContent = letter;
    contentSpan.textContent = text;
    feedbackIcon.className = 'fa-solid';
    
    // Attach single option select listener
    btn.onclick = () => handleSelectOption(letter);
}

// HANDLE SELECT OPTION
function handleSelectOption(selectedLetter) {
    const q = gameState.questions[gameState.currentQuestionIndex];
    const correctLetter = q.correctOption.toUpperCase().trim();
    
    // Disable all options
    for (const key in optionButtons) {
        optionButtons[key].disabled = true;
        optionButtons[key].classList.add('disabled');
    }
    
    const isCorrect = (selectedLetter === correctLetter);
    
    // Log results for review
    q.userAnswer = selectedLetter;
    q.isUserCorrect = isCorrect;
    
    if (isCorrect) {
        gameState.score++;
        liveScoreTag.textContent = `Score: ${gameState.score}`;
        
        optionButtons[selectedLetter].classList.add('correct');
        const icon = optionButtons[selectedLetter].querySelector('.option-feedback i');
        icon.className = 'fa-solid fa-circle-check';
        
        answerFeedback.textContent = 'Correct! Fantastic job.';
        answerFeedback.className = 'feedback-msg correct';
        
        // Show explanation if available
        if (q.explanation) {
            explanationText.textContent = q.explanation;
            explanationPanel.classList.add('active');
        }
    } else {
        gameState.wrongQuestions.push(q);
        
        optionButtons[selectedLetter].classList.add('incorrect');
        const iconWrong = optionButtons[selectedLetter].querySelector('.option-feedback i');
        iconWrong.className = 'fa-solid fa-circle-xmark';
        
        // Highlight correct option
        optionButtons[correctLetter].classList.add('correct');
        const iconCorrect = optionButtons[correctLetter].querySelector('.option-feedback i');
        iconCorrect.className = 'fa-solid fa-circle-check';
        
        answerFeedback.textContent = `Incorrect. The correct answer was ${correctLetter}.`;
        answerFeedback.className = 'feedback-msg incorrect';
    }
    
    // Display next button
    nextBtn.style.visibility = 'visible';
}

// HANDLE NEXT QUESTION
function handleNextQuestion() {
    gameState.currentQuestionIndex++;
    
    if (gameState.currentQuestionIndex < gameState.questions.length) {
        renderActiveQuestion();
    } else {
        // Complete Quiz, show results
        renderResultsScreen();
    }
}

// RENDER RESULTS SCREEN
function renderResultsScreen() {
    showScreen(resultScreen);
    
    const total = gameState.questions.length;
    const correct = gameState.score;
    const percentage = total > 0 ? Math.round((correct / total) * 100) : 0;
    
    // Congrats Message
    if (percentage === 100) {
        congratsMsg.textContent = `Wow, ${gameState.playerName}! Perfect score!`;
    } else if (percentage >= 80) {
        congratsMsg.textContent = `Excellent job, ${gameState.playerName}! You know your stuff!`;
    } else if (percentage >= 50) {
        congratsMsg.textContent = `Good effort, ${gameState.playerName}! Keep practicing!`;
    } else {
        congratsMsg.textContent = `Keep learning, ${gameState.playerName}! Review the questions below.`;
    }
    
    // Chart ring progress
    scoreFraction.textContent = `${correct}/${total}`;
    scorePercentage.textContent = `${percentage}%`;
    
    // Circular gauge calculations
    // Circumference = 2 * PI * r = 2 * 3.14159 * 45 = ~282.7px
    const circumference = 282.7;
    const dashoffset = circumference - (circumference * percentage) / 100;
    scoreCircleFill.style.strokeDashoffset = dashoffset;
    
    // Stat boxes
    statCorrect.textContent = correct;
    statTotal.textContent = total;
    statAccuracy.textContent = `${percentage}%`;
    
    // Revision Round visibility
    if (gameState.wrongQuestions.length > 0) {
        revisionNotice.classList.add('active');
        wrongCountText.textContent = gameState.wrongQuestions.length;
        revisionBtn.style.display = 'block';
    } else {
        revisionNotice.classList.remove('active');
        revisionBtn.style.display = 'none';
    }
    
    // Review list generation
    renderReviewList();

}

// GENERATE QUESTION REVIEW LIST
function renderReviewList() {
    reviewList.innerHTML = '';
    
    gameState.questions.forEach((q, idx) => {
        const item = document.createElement('div');
        item.className = 'review-item';
        
        const isCorrect = q.isUserCorrect;
        const statusText = isCorrect ? 'Correct' : 'Incorrect';
        const statusTagClass = isCorrect ? 'tag-correct' : 'tag-incorrect';
        
        const optAClass = q.correctOption === 'A' ? 'correct-picked' : (q.userAnswer === 'A' ? 'user-picked' : '');
        const optBClass = q.correctOption === 'B' ? 'correct-picked' : (q.userAnswer === 'B' ? 'user-picked' : '');
        const optCClass = q.correctOption === 'C' ? 'correct-picked' : (q.userAnswer === 'C' ? 'user-picked' : '');
        const optDClass = q.correctOption === 'D' ? 'correct-picked' : (q.userAnswer === 'D' ? 'user-picked' : '');
        
        item.innerHTML = `
            <div class="review-q-header">
                <span class="review-q-num">Q${idx + 1}</span>
                <span class="review-q-text">${escapeHTML(q.question)}</span>
                <span class="review-status-tag ${statusTagClass}">${statusText}</span>
            </div>
            <div class="review-options">
                <div class="review-opt ${optAClass}">A) ${escapeHTML(q.optionA)}</div>
                <div class="review-opt ${optBClass}">B) ${escapeHTML(q.optionB)}</div>
                <div class="review-opt ${optCClass}">C) ${escapeHTML(q.optionC)}</div>
                <div class="review-opt ${optDClass}">D) ${escapeHTML(q.optionD)}</div>
            </div>
        `;
        
        reviewList.appendChild(item);
    });
}

// START REVISION ROUND
function startRevisionRound() {
    // Set revision state
    gameState.questions = [...gameState.wrongQuestions];
    gameState.currentQuestionIndex = 0;
    gameState.score = 0;
    gameState.wrongQuestions = [];
    gameState.isRevisionMode = true;
    
    // Load screen
    showScreen(quizScreen);
    renderActiveQuestion();
}

// RESET TO HOME
function resetToHome() {
    showScreen(setupScreen);
}



// HTML ESCAPING UTILITY
function escapeHTML(str) {
    if (!str) return '';
    return str.replace(/[&<>'"]/g, 
        tag => ({
            '&': '&amp;',
            '<': '&lt;',
            '>': '&gt;',
            "'": '&#39;',
            '"': '&quot;'
        }[tag] || tag)
    );
}
