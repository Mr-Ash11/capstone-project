/*
 * MODULE: SECURITY QUESTIONS
 *
 * RESPONSIBILITY:
 * Provides the 5 canonical security questions used during registration,
 * invitation acceptance, and password recovery.
 */
#ifndef BACKEND_CORE_QUESTIONS_H
#define BACKEND_CORE_QUESTIONS_H

int security_question_count(void);
const char *security_question(int index);

#endif
