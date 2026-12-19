#include "Studio1GroupProject.h"
#include "Modules/ModuleManager.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Studio1GroupProject, "Studio1GroupProject");
DEFINE_LOG_CATEGORY(LogStudio1GroupProject);

// Categories declared by the original Group 4 character headers.
#include "S1ThirdPersonCharacter.h"
#include "S1CombatCharacter.h"
DEFINE_LOG_CATEGORY(LogTemplateCharacter);
DEFINE_LOG_CATEGORY(LogCombatCharacter);
