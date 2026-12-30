#if defined(CONF_SSH)

#include "program.h"

#include <insta/engine/shared/ssh_server.h>

CSshProgram::CSshProgram(CSshClient *pClient)
{
	m_pClient = pClient;
}

void CSshProgram::RestorePromptAfterFullscreenApplication()
{
	// TODO: it would be nice if we could restore the old prompt and log
	//       like bash does it when we open vim and close it
	//       instead of lazily clearing the entire screen
	//       but this is better than nothing for now to cleanly
	//       align the cursor again
	m_pClient->ClearCompletionPreview();
	m_pClient->SendClearScreen();
	m_pClient->m_CursorPos.y = 1;
	m_pClient->SendCursorPos(m_pClient->m_CursorPos);
	m_pClient->NewPrompt();
}

#endif
