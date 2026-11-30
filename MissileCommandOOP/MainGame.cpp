#define PLAY_IMPLEMENTATION
#include "Play.h"
#include "constants.h"
#include "GameState.h"

// Use data-oriented state as the only runtime
GameState state;

// The entry point for a PlayBuffer program
void MainGameEntry(PLAY_IGNORE_COMMAND_LINE)
{
	Play::CreateManager(DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_SCALE);

	state.SetWorldSize(DISPLAY_WIDTH, DISPLAY_HEIGHT);
	state.NewGame();

	// Audio
	Play::PlayAudio("Start");
	Play::StartAudioLoop("Music");
}

// Called by PlayBuffer every frame (60 times a second!)
bool MainGameUpdate(float elapsedTime)
{
	Play::ClearDrawingBuffer(Play::cBlack);

	state.Update(elapsedTime); // logic
	state.Draw();              // drawing

	Play::PresentDrawingBuffer();
	return Play::KeyDown(KEY_ESCAPE);
}

// Gets called once when the player quits the game
int MainGameExit(void)
{
	Play::DestroyManager();
	return PLAY_OK;
}