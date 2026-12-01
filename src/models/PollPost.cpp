#include "PollPost.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/TextParser.h"
#include "core/Writer.h"
#include <cstddef>
#include <cstdint>
#include <string>

using namespace std;

PollPost::~PollPost() {
    delete[] options_;
    delete[] votes_;
}

PollPost::PollPost(const PollPost& other)
    : Post(other) {
    try {
        if (other.optionCount_ > 0) {
            options_ = new string[other.optionCount_];
            optionCount_ = other.optionCount_;
            for (size_t i = 0; i < optionCount_; ++i) {
                options_[i] = other.options_[i];
            }
        }
        if (other.voteCount_ > 0) {
            votes_ = new PollVote[other.voteCount_];
            voteCount_ = other.voteCount_;
            for (size_t i = 0; i < voteCount_; ++i) {
                votes_[i] = other.votes_[i];
            }
        }
    }
    catch (...) {
        delete[] options_;
        delete[] votes_;
        options_ = nullptr;
        optionCount_ = 0;
        votes_ = nullptr;
        voteCount_ = 0;
        throw;
    }
}

PollPost& PollPost::operator=(const PollPost& other) {
    if (this == &other) {
        return *this;
    }
    Post::operator=(other);
    string* copiedOptions = other.optionCount_ > 0 ? new string[other.optionCount_] : nullptr;
    PollVote* copiedVotes = nullptr;

        for (size_t i = 0; i < other.optionCount_; ++i) {
            copiedOptions[i] = other.options_[i];
        }
        if (other.voteCount_ > 0) {
            copiedVotes = new PollVote[other.voteCount_];
            for (size_t i = 0; i < other.voteCount_; ++i) {
                copiedVotes[i] = other.votes_[i];
            }
        }
    
  
        delete[] copiedOptions;
        delete[] copiedVotes;
        throw;
    
    delete[] options_;
    delete[] votes_;
    options_ = copiedOptions;
    optionCount_ = other.optionCount_;
    votes_ = copiedVotes;
    voteCount_ = other.voteCount_;
    return *this;
}

void PollPost::setContent(const PostDraft& data) {
    if (data.optionCount < 2 || data.optionCount > 4 || !data.options) {
        throw RuleError("Enter two to four poll options.");
    }
    for (size_t i = 0; i < data.optionCount; ++i) {
        const string& option = data.options[i];
        if (textLength(option) > 64 || option.find_first_not_of(" \t\r\n") == string::npos) {
            throw RuleError("Poll options must be distinct and 1-64 characters.");
        }
        for (size_t j = 0; j < i; ++j) {
            if (data.options[j] == option) {
                throw RuleError("Poll options must be distinct and 1-64 characters.");
            }
        }
    }
    string* nextOptions = new string[data.optionCount];
    for (size_t i = 0; i < data.optionCount; ++i) {
        nextOptions[i] = data.options[i];
    }