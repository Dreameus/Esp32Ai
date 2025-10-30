#include "quiz.h"

void QuizEngine::begin() {
  topics = {"Algorithms", "C++ basics", "Networks", "Math"};

  auto addQuestion = [&](const String &topic, const char *question, const char *a, const char *b, const char *c, const char *d, char answer, const char *explanation) {
    QuizQuestion q;
    q.topic = topic;
    q.question = question;
    q.options[0] = a;
    q.options[1] = b;
    q.options[2] = c;
    q.options[3] = d;
    q.answer = answer;
    q.explanation = explanation;
    fallback[topic].push_back(q);
  };

  addQuestion("Algorithms", "What is the average-case time complexity of quicksort?", "O(n)", "O(n log n)", "O(n^2)", "O(log n)", 'B', "Partitioning keeps list halves balanced on average.");
  addQuestion("Algorithms", "Which data structure is ideal for implementing BFS?", "Stack", "Queue", "Priority Queue", "Array", 'B', "BFS explores in layers, so FIFO order is needed.");
  addQuestion("Algorithms", "Dijkstra's algorithm fails when edges have?", "Positive weights", "Zero weights", "Negative weights", "Distinct weights", 'C', "Negative weights can cause repeated relaxation.");
  addQuestion("Algorithms", "Merge sort's auxiliary space complexity is?", "O(1)", "O(log n)", "O(n)", "O(n log n)", 'C', "Merging requires a full copy of the array.");
  addQuestion("Algorithms", "Which algorithm uses a pivot element?", "Merge sort", "Counting sort", "Quicksort", "Heap sort", 'C', "Quicksort partitions around a pivot.");

  addQuestion("C++ basics", "What does RAII stand for?", "Random Access in Interfaces", "Resource Allocation Is Initialization", "Runtime Automatic Initialization Interface", "Reassign All Instance Items", 'B', "RAII ties resource lifetime to object lifetime.");
  addQuestion("C++ basics", "Which header provides std::vector?", "<vector>", "<array>", "<list>", "<deque>", 'A', "Containers live in their matching headers.");
  addQuestion("C++ basics", "What is the output type of sizeof?", "int", "size_t", "long", "double", 'B', "sizeof yields size_t in C++.");
  addQuestion("C++ basics", "Which keyword prevents inheritance?", "static", "final", "explicit", "virtual", 'B', "final marks a class or method as non-overridable.");
  addQuestion("C++ basics", "Which cast is safest for downcasting polymorphic types?", "static_cast", "reinterpret_cast", "dynamic_cast", "const_cast", 'C', "dynamic_cast checks RTTI at runtime.");

  addQuestion("Networks", "Which layer does TCP operate on?", "Application", "Transport", "Network", "Link", 'B', "TCP is a transport-layer protocol.");
  addQuestion("Networks", "CIDR /24 provides how many host addresses?", "128", "254", "256", "510", 'B', "/24 leaves 8 bits, minus network/broadcast.");
  addQuestion("Networks", "HTTPS primarily adds which feature?", "Compression", "Encryption", "Caching", "Routing", 'B', "HTTPS wraps HTTP in TLS for confidentiality.");
  addQuestion("Networks", "Which protocol resolves IP to MAC?", "DHCP", "ARP", "BGP", "SMTP", 'B', "ARP maps IP addresses to link-layer addresses.");
  addQuestion("Networks", "Latency is measured in?", "Bytes", "Packets", "Seconds", "Cycles", 'C', "Latency is a time measurement.");

  addQuestion("Math", "Derivative of sin(x) is?", "cos(x)", "-cos(x)", "sin(x)", "-sin(x)", 'A', "Derivative of sine is cosine.");
  addQuestion("Math", "Integral of 1/x dx equals?", "ln|x| + C", "1/x + C", "x ln x", "x^2/2 + C", 'A', "Integral of 1/x is the natural log.");
  addQuestion("Math", "What is e approximately?", "1.41", "2.72", "3.14", "1.62", 'B', "Euler's number is about 2.718.");
  addQuestion("Math", "Matrix determinant of identity is?", "0", "n", "1", "n!", 'C', "Identity matrix has determinant 1.");
  addQuestion("Math", "What is 2^5?", "16", "32", "25", "64", 'B', "2 multiplied 5 times gives 32.");
}

void QuizEngine::addTopic(const String &topic) {
  if (topic.length() == 0) return;
  for (auto &t : topics) {
    if (t.equalsIgnoreCase(topic)) {
      return;
    }
  }
  topics.push_back(topic);
}

void QuizEngine::setTopic(const String &topic) {
  activeTopic = topic;
  session.clear();
  session.resize(QUESTIONS_PER_SESSION);
  index = 0;
  correctCount = 0;
  currentStreak = 0;
  bestStreak = 0;
  sessionStart = millis();
}

SessionQuestion &QuizEngine::current() {
  return session[index];
}

void QuizEngine::next() {
  if (index + 1 < session.size()) {
    index++;
  }
}

void QuizEngine::previous() {
  if (index > 0) {
    index--;
  }
}

bool QuizEngine::ensureQuestion(NetworkManager &net, String &error) {
  SessionQuestion &sq = current();
  if (sq.loaded) return true;
  QuizQuestion question;
  bool apiSuccess = false;
  if (net.isConnected()) {
    apiSuccess = net.requestQuestion(activeTopic, question, error);
  }
  if (!apiSuccess) {
    question = nextFallback();
    error = "Using offline question";
  }
  sq.data = question;
  sq.loaded = true;
  return true;
}

bool QuizEngine::answer(char choice, size_t &scoreOut, size_t &streakOut, String &feedback) {
  SessionQuestion &sq = current();
  if (!sq.loaded) {
    feedback = "Loading";
    return false;
  }
  if (sq.answered) {
    feedback = "Already answered";
    return false;
  }
  sq.answered = true;
  sq.selected = choice;
  sq.correct = (sq.data.answer == choice);
  if (sq.correct) {
    correctCount++;
    currentStreak++;
    if (currentStreak > bestStreak) {
      bestStreak = currentStreak;
    }
    feedback = "Correct!";
  } else {
    currentStreak = 0;
    feedback = "Incorrect";
  }
  scoreOut = correctCount;
  streakOut = currentStreak;
  return sq.correct;
}

QuizResult QuizEngine::finalize() const {
  QuizResult result;
  result.total = QUESTIONS_PER_SESSION;
  result.correct = correctCount;
  result.streak = bestStreak;
  result.elapsedMs = millis() - sessionStart;
  return result;
}

QuizQuestion QuizEngine::nextFallback() {
  auto &bank = fallback[activeTopic];
  if (bank.empty()) {
    QuizQuestion q;
    q.topic = activeTopic;
    q.question = "Define a key idea about " + activeTopic + ".";
    q.options[0] = "Concept";
    q.options[1] = "Example";
    q.options[2] = "Use case";
    q.options[3] = "Counterpoint";
    q.answer = 'A';
    q.explanation = "Customize this topic in the app.";
    return q;
  }
  size_t &cursor = fallbackCursor[activeTopic];
  if (cursor >= bank.size()) {
    cursor = 0;
  }
  QuizQuestion q = bank[cursor];
  cursor = (cursor + 1) % bank.size();
  return q;
}

