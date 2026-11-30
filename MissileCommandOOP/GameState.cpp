#include "GameState.h"

GameState::GameState()
{
	ClearGame();
}

GameState::~GameState()
{
	ClearGame();
}

void GameState::SetWorldSize(int width, int height)
{
	worldWidth = width;
	worldHeight = height;
}

// Setup
void GameState::LoadSprites()
{
	spriteCity = Play::GetSpriteId("city");
	spriteBase = Play::GetSpriteId("missile_base");
	spriteRubble = Play::GetSpriteId("rubble");

	// Top centre of the base sprite from origin
	baseLaunchOffset = Play::Vector2D(0.0f, 0.0f);
	if (spriteBase >= 0)
	{
		Play::Point2D origin = Play::GetSpriteOrigin(spriteBase);
		float width = (float)Play::GetSpriteWidth(spriteBase);
		float height = (float)Play::GetSpriteHeight(spriteBase);
		baseLaunchOffset = Play::Vector2D(width / 2.0f - origin.x, height - origin.y);
	}
}

void GameState::NewGame()
{
	ClearGame();
	LoadSprites();

	// Create cities
	int numCities = 6;
	int offset = worldWidth / (numCities + 1);
	for (int i = 0; i < numCities; i++)
	{
		city_pos.push_back(Play::Point2D(float(i + 1) * offset, GROUND_LEVEL));
		city_alive.push_back(true);
	}

	// Create missile bases
	int numBases = 3;
	float offsetF = (float)worldWidth / 7.0f;
	for (int i = 0; i < numBases; i++)
	{
		base_pos.push_back(Play::Point2D((offsetF * i * 2.0f) + offsetF * 1.4f, GROUND_LEVEL));
		base_missileCount.push_back(BASE_MAX_MISSILES);
		base_timeSinceReload.push_back(0.0f);
		base_alive.push_back(true);
		base_health.push_back(BASE_HEALTH);
	}

	// Pre-allocate memory in bulk
	missile_origin.reserve(64);
	missile_target.reserve(64);
	missile_pos.reserve(64);
	missile_distanceTravelled.reserve(64);
	missile_speed.reserve(64);
	missile_color.reserve(64);

	explosion_pos.reserve(32);
	explosion_radius.reserve(32);
	explosion_life.reserve(32);
	pending_blast.reserve(32);
}

void GameState::ClearGame()
{
	missile_origin.clear();
	missile_target.clear();
	missile_pos.clear();
	missile_distanceTravelled.clear();
	missile_speed.clear();
	missile_color.clear();

	explosion_pos.clear();
	explosion_radius.clear();
	explosion_life.clear();
	pending_blast.clear();

	city_pos.clear();
	city_alive.clear();

	base_pos.clear();
	base_missileCount.clear();
	base_timeSinceReload.clear();
	base_alive.clear();
	base_health.clear();

	spriteCity = -1;
	spriteBase = -1;
	spriteRubble = -1;

	timeSinceLastHostileMissile = 0.0f;
	timeBetweenHostileMissiles = HOSTILE_SPAWN_INTERVAL_INIT;
	hostileMissileSpeed = HOSTILE_MISSILE_SPEED_INIT;
	mouseFired = false;
	score = 0;
	gameOver = false;
}

// Spawning and removing
// Spawn a single hostile missile with randomized origin and target
void GameState::SpawnHostileMissile()
{
	Play::Point2D origin((float)Play::RandomRoll(worldWidth), (float)worldHeight);
	Play::Point2D target((float)Play::RandomRoll(worldWidth), GROUND_LEVEL);
	SpawnMissile(origin, target, hostileMissileSpeed, Play::cRed);
}

void GameState::SpawnMissile(Play::Point2D origin, Play::Point2D target, float speed, Play::Colour color)
{
	missile_origin.push_back(origin);
	missile_target.push_back(target);
	missile_pos.push_back(origin);
	missile_distanceTravelled.push_back(0.0f);
	missile_speed.push_back(speed);
	missile_color.push_back(color);

	// Hostile = travels downwards
	if (origin.y > target.y)
		Play::PlayAudio("Enemies");
	else
		Play::PlayAudio("Missile");
}

void GameState::RemoveMissile(size_t index, bool awardScore)
{
	bool wasHostile = missile_origin[index].y > missile_target[index].y;

	// Move the last missile into this slot then delete the last slot (swap and pop)
	size_t last = missile_origin.size() - 1;
	if (index != last)
	{
		missile_origin[index] = missile_origin[last];
		missile_target[index] = missile_target[last];
		missile_pos[index] = missile_pos[last];
		missile_distanceTravelled[index] = missile_distanceTravelled[last];
		missile_speed[index] = missile_speed[last];
		missile_color[index] = missile_color[last];
	}
	missile_origin.pop_back();
	missile_target.pop_back();
	missile_pos.pop_back();
	missile_distanceTravelled.pop_back();
	missile_speed.pop_back();
	missile_color.pop_back();

	if (wasHostile && awardScore)
		score += SCORE_MISSILE;
}

void GameState::SpawnExplosion(const Play::Point2D& pos)
{
	explosion_pos.push_back(pos);
	explosion_radius.push_back(0.0f);
	explosion_life.push_back(EXPLOSION_MAX_LIFE);

	// Damage is dealt once
	pending_blast.push_back(pos);

	Play::PlayAudio("Explosion");
}

void GameState::RemoveExplosion(size_t index)
{
	size_t last = explosion_pos.size() - 1;
	if (index != last)
	{
		explosion_pos[index] = explosion_pos[last];
		explosion_radius[index] = explosion_radius[last];
		explosion_life[index] = explosion_life[last];
	}
	explosion_pos.pop_back();
	explosion_radius.pop_back();
	explosion_life.pop_back();
}

void GameState::FireFromClosestBase(const Play::Point2D& target)
{
	// Can't fire below the launch height and keeps player missiles always travelling upwards
	if (target.y <= GROUND_LEVEL + baseLaunchOffset.y) return;

	// Find closest alive base with missiles
	int bestIndex = -1;
	float bestDistanceSqr = 1e9f;
	for (size_t i = 0; i < base_pos.size(); i++)
	{
		if (!base_alive[i]) continue;
		if (base_missileCount[i] <= 0) continue;
		float distanceSqr = (base_pos[i] - target).LengthSqr();
		if (distanceSqr < bestDistanceSqr)
		{
			bestDistanceSqr = distanceSqr;
			bestIndex = (int)i;
		}
	}
	if (bestIndex == -1) return;

	SpawnMissile(base_pos[bestIndex] + baseLaunchOffset, target, BASE_MISSILE_SPEED, Play::cBlue);
	base_missileCount[bestIndex] -= 1;
}

// Game logic
void GameState::Update(float elapsedTime)
{
	HandleInput();

	if (gameOver) return;

	SpawnHostiles(elapsedTime);
	ReloadBases(elapsedTime);
	UpdateMissiles(elapsedTime);
	ApplyBlastDamage();
	UpdateExplosions(elapsedTime);
	CheckGameOver();
}

void GameState::HandleInput()
{
	// Restart
	if (Play::KeyPressed(Play::KEY_ENTER))
	{
		Play::StopAudio("Music");
		NewGame();
		Play::PlayAudio("Start");
		Play::StartAudioLoop("Music");
		return;
	}

	if (gameOver) return;

	Play::Point2D mousePos = Play::Input::GetMousePos();

	// Fire with left mouse
	bool mouseDown = Play::Input::GetMouseDown(Play::Input::MouseButton::BUTTON_LEFT);
	if (mouseDown && !mouseFired)
	{
		mouseFired = true;
		FireFromClosestBase(mousePos);
	}
	if (!mouseDown)
		mouseFired = false;

	// Fire with E key
	if (Play::KeyPressed(Play::KEY_E))
		FireFromClosestBase(mousePos);
}

void GameState::SpawnHostiles(float elapsedTime)
{
	timeSinceLastHostileMissile += elapsedTime;
	if (timeSinceLastHostileMissile >= timeBetweenHostileMissiles)
	{
		SpawnHostileMissile();
		timeSinceLastHostileMissile = 0.0f;
		timeBetweenHostileMissiles = std::fmaxf(HOSTILE_SPAWN_MIN, timeBetweenHostileMissiles - HOSTILE_SPAWN_DECREASE);
		hostileMissileSpeed = std::fminf(HOSTILE_MISSILE_SPEED_MAX, hostileMissileSpeed + HOSTILE_SPEED_RAMP_PER_SPAWN);
	}
}

void GameState::ReloadBases(float elapsedTime)
{
	for (size_t b = 0; b < base_pos.size(); b++)
	{
		if (!base_alive[b]) continue;
		if (base_missileCount[b] >= BASE_MAX_MISSILES) continue;

		base_timeSinceReload[b] += elapsedTime;
		if (base_timeSinceReload[b] >= BASE_RELOAD_TIME)
		{
			base_missileCount[b]++;
			base_timeSinceReload[b] = 0.0f;
		}
	}
}

// One transformation for ALL missiles (hostile and player)
void GameState::UpdateMissiles(float elapsedTime)
{
	for (size_t i = 0; i < missile_origin.size(); )
	{
		missile_distanceTravelled[i] += missile_speed[i] * elapsedTime;

		Play::Vector2D toTarget = missile_target[i] - missile_origin[i];
		float totalDistance = toTarget.Length();

		if (missile_distanceTravelled[i] >= totalDistance)
		{
			// Reached target and explode
			SpawnExplosion(missile_target[i]);
			RemoveMissile(i, false);
		}
		else
		{
			missile_pos[i] = missile_origin[i] + toTarget * (missile_distanceTravelled[i] / totalDistance);
			i++;
		}
	}
}

void GameState::ApplyBlastDamage()
{
	for (size_t e = 0; e < pending_blast.size(); e++)
	{
		const Play::Point2D& blast = pending_blast[e];

		// Cities
		for (size_t c = 0; c < city_pos.size(); c++)
		{
			if (!city_alive[c]) continue;
			if ((city_pos[c] - blast).Length() <= EXPLOSION_MAX_RADIUS)
			{
				city_alive[c] = false;
				score -= SCORE_CITY;
				Play::PlayAudio("Building");
			}
		}

		// Bases
		for (size_t b = 0; b < base_pos.size(); b++)
		{
			if (!base_alive[b]) continue;
			if ((base_pos[b] - blast).Length() <= EXPLOSION_MAX_RADIUS)
			{
				base_health[b] -= BASE_DAMAGE;
				if (base_health[b] <= 0)
				{
					base_alive[b] = false;
					score -= SCORE_BASE;
					Play::PlayAudio("Building");
				}
			}
		}

		// Hostile missiles
		for (size_t m = 0; m < missile_origin.size(); )
		{
			bool isHostile = missile_origin[m].y > missile_target[m].y;
			if (isHostile && (missile_pos[m] - blast).Length() <= EXPLOSION_MAX_RADIUS)
				RemoveMissile(m, true); // awards SCORE_MISSILE
			else
				m++;
		}
	}
	pending_blast.clear();
}

void GameState::UpdateExplosions(float elapsedTime)
{
	for (size_t i = 0; i < explosion_pos.size(); )
	{
		explosion_life[i] -= elapsedTime;

		if (explosion_life[i] <= 0.0f)
		{
			RemoveExplosion(i);
		}
		else
		{
			float lifeFraction = 1.0f - (explosion_life[i] / EXPLOSION_MAX_LIFE);
			explosion_radius[i] = EXPLOSION_MAX_RADIUS * lifeFraction;
			i++;
		}
	}
}

void GameState::CheckGameOver()
{
	for (size_t c = 0; c < city_alive.size(); c++)
	{
		if (city_alive[c]) return; // at least one city left
	}

	gameOver = true;
	Play::StopAudio("Music");
}

// Drawing
void GameState::Draw() const
{
	DrawGround();
	DrawCities();
	DrawBases();
	DrawMissiles();
	DrawExplosions();
	DrawHUD();
}

void GameState::DrawGround() const
{
	Play::DrawRect(Play::Point2D(0, 0), Play::Point2D((float)worldWidth, GROUND_LEVEL), Play::cYellow, true);
}

void GameState::DrawCities() const
{
	for (size_t c = 0; c < city_pos.size(); c++)
	{
		if (city_alive[c])
			Play::DrawSprite(spriteCity, city_pos[c], 0);
		else if (spriteRubble >= 0)
			Play::DrawSprite(spriteRubble, city_pos[c], 0);
		else
			Play::DrawSpriteTransparent(spriteCity, city_pos[c], 0, 1.0f, Play::cRed);
	}
}

void GameState::DrawBases() const
{
	for (size_t b = 0; b < base_pos.size(); b++)
	{
		if (!base_alive[b])
		{
			if (spriteRubble >= 0)
				Play::DrawSprite(spriteRubble, base_pos[b], 0);
			else if (spriteBase >= 0)
				Play::DrawSpriteTransparent(spriteBase, base_pos[b], 0, 1.0f, Play::cRed);
			continue;
		}

		if (spriteBase >= 0)
		{
			Play::DrawSprite(spriteBase, base_pos[b], 0);
			Play::Point2D origin = Play::GetSpriteOrigin(spriteBase);
			Play::DrawDebugText(base_pos[b] + Play::Vector2f(origin.x + 6, -8), std::to_string(base_missileCount[b]).c_str(), Play::cBlack);
		}
		else
		{
			Play::DrawRect(base_pos[b] - Play::Point2D(6, 0), base_pos[b] + Play::Point2D(6, 10), Play::cWhite, true);
			Play::DrawDebugText(base_pos[b] + Play::Vector2f(6, -8), std::to_string(base_missileCount[b]).c_str(), Play::cBlack);
		}
	}
}

void GameState::DrawMissiles() const
{
	// Uses the position already calculated in UpdateMissiles
	for (size_t i = 0; i < missile_origin.size(); i++)
	{
		Play::DrawLine(missile_origin[i], missile_pos[i], missile_color[i]);
		Play::DrawPixel(missile_pos[i], Play::cWhite);
		Play::DrawCircle(missile_target[i], 2, missile_color[i]);
	}
}

void GameState::DrawExplosions() const
{
	static const Play::Colour colours[5] = { Play::cWhite, Play::cGrey, Play::cYellow, Play::cOrange, Play::cRed };

	for (size_t i = 0; i < explosion_pos.size(); i++)
	{
		int colourIndex = (Play::frameCount / 4 + (int)i) % 5; // flashes over time and always in range 0-4
		Play::DrawCircle(explosion_pos[i], (int)explosion_radius[i], colours[colourIndex]);
	}
}

void GameState::DrawHUD() const
{
	// Reticle
	Play::DrawCircle(Play::Input::GetMousePos(), 2, Play::cWhite);

	// Score
	Play::DrawDebugText(Play::Point2D(22, (float)worldHeight - 127), std::to_string(score).c_str(), Play::cBlack);

	// Game over
	if (gameOver)
	{
		Play::DrawDebugText(Play::Point2D(worldWidth / 2, worldHeight / 2 + 8), "GAME OVER", Play::cRed);
		Play::DrawDebugText(Play::Point2D(worldWidth / 2, worldHeight / 2 - 8), "PRESS ENTER", Play::cWhite);
	}
}