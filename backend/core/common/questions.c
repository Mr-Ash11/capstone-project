/*
 * MODULE: SECURITY QUESTIONS IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Stores and returns the fixed list of 5 security recovery questions.
 */
#include "backend/core/common/questions.h"

static const char *g_questions[5] = {
    "What was the name of your first school?",
    "What was your childhood nickname?",
    "What is the name of your favorite teacher?",
    "In which town were you born?",
    "What was the name of your first pet?"
};

int security_question_count(void)
{
    return 5;
}

const char *security_question(int index)
{
    return (index >= 0 && index < 5) ? g_questions[index] : "";
}
