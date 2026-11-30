#pragma once
#include "Play.h"
#include "constants.h"

class GameState
{
public:
	GameState();
	~GameState();

	void SetWorldSize(int width, int height);
	void NewGame();
	void ClearGame();
	void Update(float elapsedTime);
	void Draw() const;              

private:
	// Missiles (hostile and player are using same layout)
	std::vector<Play::Point2D> missile_origin;
	std::vector<Play::Point2D> missile_target;
	std::vector<Play::Point2D> missile_pos;
	std::vector<float> missile_distanceTravelled;
	std::vector<float> missile_speed;
	std::vector<Play::Colour> missile_color;

	// Explosions
	std::vector<Play::Point2D> explosion_pos;
	std::vector<float> explosion_radius; // current visual radius
	std::vector<float> explosion_life;   // remaining life

	// Blasts
	std::vector<Play::Point2D> pending_blast;

	// Cities
	std::vector<Play::Point2D> city_pos;
	std::vector<bool> city_alive;

	// Missile bases
	std::vector<Play::Point2D> base_pos;
	std::vector<int> base_missileCount;
	std::vector<float> base_timeSinceReload;
	std::vector<bool> base_alive;
	std::vector<int> base_health;

	// Missile launch offset
	Play::Vector2D baseLaunchOffset;

	// Cached sprite ids
	int spriteCity;
	int spriteBase;
	int spriteRubble;

	// Input
	bool mouseFired;

	// World and timing
	float timeSinceLastHostileMissile;
	float timeBetweenHostileMissiles;
	float hostileMissileSpeed;
	int worldWidth;
	int worldHeight;

	// Score and state
	int score;
	bool gameOver;

	// Logic steps
	void HandleInput();
	void SpawnHostiles(float elapsedTime);
	void ReloadBases(float elapsedTime);
	void UpdateMissiles(float elapsedTime);
	void ApplyBlastDamage();
	void UpdateExplosions(float elapsedTime);
	void CheckGameOver();

	// Drawing steps
	void DrawGround() const;
	void DrawCities() const;
	void DrawBases() const;
	void DrawMissiles() const;
	void DrawExplosions() const;
	void DrawHUD() const;

	// Helpers
	void LoadSprites();
	void SpawnHostileMissile();
	void SpawnMissile(Play::Point2D origin, Play::Point2D target, float speed, Play::Colour color);
	void RemoveMissile(size_t index, bool awardScore = true);
	void SpawnExplosion(const Play::Point2D& pos);
	void RemoveExplosion(size_t index);
	void FireFromClosestBase(const Play::Point2D& target);
};