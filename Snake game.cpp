// надо сделать:
// 1. Добавить звуки и фоновую музыку для меню и игры +
// 2. добавить изменение цвета хвоста+
// 3. добавить цвета при съедании яблока +
// 4. проработать движение(чтобы не вылетало) +
// 5. добавить возможноть двигатся на WASD +
// 7. добавить спец яблоки +
// 8. иконку для ярлыка+
// 9. сделать экран победы с количеством смертей и титрами+
// 10.добавит вкладку HOW to play +
// 12.добавить окошко с наушниками
// 13. добавить несколько песен в секрет+
// 14. закинуть на гит с инструкцией


#include<SFML/Graphics.hpp>
#include<SFML/Audio.hpp>
#include<vector>
#include<cstdlib>
#include<ctime>
#include<iostream>
#include<fstream>
#include<memory>
#include<cmath>


const int CELL_SIZE = 32;
const int GRID_WIDTH = 22;
const int GRID_HEIGHT = 22;
const int WINDOW_WIDTH = CELL_SIZE * GRID_WIDTH;
const int WINDOW_HEIGHT = CELL_SIZE * GRID_HEIGHT;

enum Directions {UP, DOWN, RIGHT, LEFT};
enum GameStates{MENU, PLAYING, GAME_OVER, WIN,};

std::vector<sf::Vector2i> snake;
sf::Vector2i apple;
Directions dir;
float moveTimer;
float moveDelay = 0.15f;
int score = 0;
int highScore = 0;
bool secret = false;
float rainbowTimer = 0.f;
Directions nextDir;
bool isSpecialAppleActive = false;
sf::Vector2i specialApple;
float specialAppleTimer = 0.f;
float specialSpawnTimer = 0.f;
bool isSpeedBoostActive = false;
float speedBoostTimer = 0.f;
int deathCount = 0;
float winAnimationTimer = 0.f;

struct Particle {
	sf::Vector2i  position;
	int targetDistance;
	int currentDistance;
	sf::Color color;
	int direction;
};
std::vector<Particle> particles;
float particleTimer = 0.f;
float particleUpdateDelay = 0.05f;



void resetGame() {
	snake.clear();
	snake.push_back({ GRID_WIDTH / 2,GRID_HEIGHT / 2 });
	apple = { 5,5 };
	dir = RIGHT;
	moveTimer = 0.f;
	score = 0;
	secret = false;
	float rainbowTimer = 0.f;
	nextDir = RIGHT;
	bool isSpecialAppleActive = false;
	sf::Vector2i specialApple;
	float specialAppleTimer = 0.f;
	float specialSpawnTimer = 0.f;
	bool isSpeedBoostActive = false;
	float speedBoostTimer = 0.f;
	particles.clear();
	winAnimationTimer = 0;
}

void loadHighScore() {
	std::ifstream file("Highscore.txt");
	if (file.is_open()) {
		if (!(file >> highScore)) {
			highScore = 0;
		}
		if (!(file >> deathCount)) {
			deathCount = 0;
		}
		file.close();
	}
	else {
		highScore = 0;
		deathCount = 0;
	}
}

void saveHighScore() {
	if (score > highScore) {
		highScore = score;
	}
		std::ofstream file("Highscore.txt");
		if (file.is_open()) {
			file << highScore << std::endl;
			file << deathCount << std::endl;
			file.close();
		}
}

void playCurrentTrack(std::vector<std::unique_ptr<sf::Music>>& playList, int index) {
	for (auto& music : playList) {
		music->stop();
	}
	if (!playList.empty()) {
		playList[index]->play();
	}
}

int main() {
	srand(time(0));
	
	sf::RenderWindow window(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "Snake");
	sf::Image icon;
	if (icon.loadFromFile("Snake.png")) {
		window.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());
	}
	sf::Font font;
	if (!font.loadFromFile("Font1.ttf")) {
		std::cout << "Font error!" << std::endl;
		return -1;
	}
	sf::SoundBuffer eatBuffer;
	if (!eatBuffer.loadFromFile("Apple eat.wav")) {
		std::cout << "Error loading Apple eat.wav" << std::endl;
	}
	sf::Sound eatSound(eatBuffer);

	sf::Music menuMusic;
	if (!menuMusic.openFromFile("Menu1.wav")) {
		std::cout << "Error opening Menu1.wav" << std::endl;
	}
	
	
	std::vector<std::unique_ptr<sf::Music>> gamePlayList;
	std::vector<std::string> trackNames = { "Game1.wav", "Game2.wav", "Game3.wav","Game4.wav","Game5.wav","Game6.wav", "Game7.wav" };
	for (const auto& name : trackNames) {
		auto music = std::make_unique<sf::Music>();
		if (music->openFromFile(name)) {
			music->setVolume(75.f);
			gamePlayList.push_back(std::move(music));
		}
		else {
			std::cout << "Error loading" << name << std::endl;
		}
	}
	int currentTrack = 0;
	int secretNumb = 0;
	std::vector<std::unique_ptr<sf::Music>> secretPlayList;
	std::vector<std::string> secretNames = { "Secret1.wav", "Secret2.wav", "Secret3.wav", "Secret4.wav" };
	for (const auto& name: secretNames) {
		auto music = std::make_unique<sf::Music>();
		if (music->openFromFile(name)) {
			music->setVolume(75.f);
			secretPlayList.push_back(std::move(music));
		}
		else {
			std::cout << "Error loadind secret music" << name << std::endl;
		}
	}

	menuMusic.setLoop(true);
	menuMusic.play();
	menuMusic.setVolume(75.f);
	loadHighScore();
	resetGame();

	GameStates state = MENU;
	sf::Clock clock;
	while (window.isOpen()) {
		float deltaTime = clock.restart().asSeconds();

		sf::Event event;
		while (window.pollEvent(event)) {
			if (event.type == sf::Event::Closed)
				window.close();
			if (event.type == sf::Event::KeyPressed) {
				if (state == MENU) {
					if (event.key.code == sf::Keyboard::Enter) {
						resetGame();
						//смена музыки 
						state = PLAYING;
						menuMusic.stop();
						playCurrentTrack(gamePlayList, currentTrack);
					}
					if (event.key.code == sf::Keyboard::Escape) {
						window.close();
					}
				}
				else if (state == PLAYING) {
					// не позволяем змейке разворачиватся на 180 градусов
					if (event.key.code == sf::Keyboard::Up && dir != DOWN) nextDir = UP;
					if (event.key.code == sf::Keyboard::Down && dir != UP) nextDir = DOWN;
					if (event.key.code == sf::Keyboard::Right && dir != LEFT) nextDir = RIGHT;
					if (event.key.code == sf::Keyboard::Left && dir != RIGHT) nextDir = LEFT;

					if (event.key.code == sf::Keyboard::W && dir != DOWN) nextDir = UP;
					if (event.key.code == sf::Keyboard::S && dir != UP)nextDir = DOWN;
					if (event.key.code == sf::Keyboard::D && dir != LEFT) nextDir = RIGHT;
					if (event.key.code == sf::Keyboard::A && dir != RIGHT)nextDir = LEFT;
					if (score < 500) {
						if (event.key.code == sf::Keyboard::C) {
							if (!secret && !gamePlayList.empty()) {
								currentTrack = (currentTrack + 1) % gamePlayList.size();
								playCurrentTrack(gamePlayList, currentTrack);
								std::cout << "Current track: " << currentTrack + 1 << std::endl;
							}
						}
					}
					else if (event.key.code == sf::Keyboard::C) {
						if (!secretPlayList.empty()) { 
							secretNumb = (secretNumb + 1) % secretPlayList.size();
							playCurrentTrack(secretPlayList, secretNumb);
							std::cout << "Secret track: " << secretNumb + 1 << std::endl;

						}
					}
				}
				else if (state == GAME_OVER) {
					if (event.key.code == sf::Keyboard::Enter) {
						resetGame();
						menuMusic.stop();
						playCurrentTrack(gamePlayList, currentTrack);
						state = PLAYING;
					}
					if (event.key.code == sf::Keyboard::Escape) {
						state = MENU;
						//смена музыки
						for (auto& music : gamePlayList) {
							music->stop();
						}
						for (auto& music : secretPlayList) {
							music->stop();
						}

						menuMusic.play();

					}
				}
				else if (state == WIN) {
					if (event.key.code == sf::Keyboard::Enter) {
						state = MENU;
						for (auto& music : gamePlayList) {
							music->stop();
						}
						for (auto& music : secretPlayList) {
							music->stop();
						}
						winAnimationTimer = 0.f;
					}
				}
			}
			//начало игры через мышку
			if (event.type == sf::Event::MouseButtonPressed) {
				if (event.mouseButton.button == sf::Mouse::Left) {
					if (state == MENU || state == GAME_OVER) {
						resetGame();
						state = PLAYING;
						menuMusic.stop();
						playCurrentTrack(gamePlayList, currentTrack);
					}
				}
			}
		}
	//делаем ускорение для спец яблока
		if (state == PLAYING) {
			if (score >= 250) {
				if (!isSpecialAppleActive && !isSpeedBoostActive) {
					specialSpawnTimer += deltaTime;
					if (specialSpawnTimer >= 5.f) {
						bool placed = false;
						while (!placed) {
							specialApple.x = rand() % GRID_WIDTH;
							specialApple.y = rand() % GRID_HEIGHT;
							placed = true;
							for (auto& seg : snake) {
								if (seg == specialApple) { placed = false; break; }
							}
						}
						isSpecialAppleActive = true;
						specialAppleTimer = 3.f;
						specialSpawnTimer = 0.f;
					}
				}
			}
			if (isSpecialAppleActive) {
				specialAppleTimer -= deltaTime;
				if (specialAppleTimer <= 0.f) {
					isSpecialAppleActive = false;
				}
			}
			if (isSpeedBoostActive) {
				speedBoostTimer -= deltaTime;
				if (speedBoostTimer <= 0.f) {
					isSpeedBoostActive = false;
				}
			}
			// создаём лимит на движение что бы змейка не летала как пуля
			moveTimer += deltaTime;
			float currentDelay = isSpeedBoostActive ? (moveDelay / 2.f) : moveDelay;
			//движение частиц
			particleTimer += deltaTime;
			if (particleTimer >= particleUpdateDelay) {
				particleTimer = 0.f;
				for (int i = particles.size() - 1;i >= 0;i--) {
					particles[i].currentDistance++;
					if (particles[i].direction == 0)particles[i].position.y -= 1;
					else if (particles[i].direction == 1)particles[i].position.y += 1;
					else if (particles[i].direction == 2)particles[i].position.x -= 1;
					else if (particles[i].direction == 3)particles[i].position.x += 1;

					bool outOfBounds = (particles[i].position.x < 0 ||
						particles[i].position.x >= GRID_WIDTH ||
						particles[i].position.y < 0 ||
						particles[i].position.y >= GRID_HEIGHT
						);

					if (outOfBounds){

						particles.erase(particles.begin() + i);
					}
				}
			}

			if (moveTimer >= currentDelay) {
				moveTimer = 0.f;
				dir = nextDir;
				// создаём голову и пррнцип следование головы движению
				sf::Vector2i newHead = snake[0];
				if (dir == UP) newHead.y--;
				if (dir == DOWN) newHead.y++;
				if (dir == RIGHT) newHead.x++;
				if (dir == LEFT) newHead.x--;
				// если голова стукнется со стенками
				if (newHead.x < 0 || newHead.x >= GRID_WIDTH
					|| newHead.y < 0 || newHead.y >= GRID_HEIGHT) {
					deathCount++;
					saveHighScore();
					for (auto& music : gamePlayList) {
						music->stop();
					}
					for (auto& music : secretPlayList) {
						music->stop();
					}
					menuMusic.play();
				
					state = GAME_OVER;
				}
				else {
					// если голова стукнется с телом
					for (size_t i = 0;i < snake.size() -1;i++) {
						if (snake[i] == newHead) {
							deathCount++;
							saveHighScore();
							for (auto& music : gamePlayList) {
								music->stop();
							}
							for (auto& music : secretPlayList) {
								music->stop();
							}
							menuMusic.play();
							
							state = GAME_OVER;
						}
					}
					if (state == PLAYING) {
						//сделали новую голову для движения
						snake.insert(snake.begin(), newHead);

						if (newHead == apple) {
							score += 15;
							eatSound.play();
							if (score >= 750) {
								particles.push_back({ { apple.x, apple.y }, 0,0, sf::Color(155, 52, 235), 0 });
								particles.push_back({ { apple.x, apple.y }, 0,0, sf::Color::Yellow, 1 });
								particles.push_back({ { apple.x, apple.y }, 0,0, sf::Color::Cyan, 2 });
								particles.push_back({ { apple.x, apple.y }, 0,0, sf::Color::Magenta,3 });
							}
							if (score >= 500 && !secret) {
								secret = true;
								for (auto& music : gamePlayList) {
									music->stop();
								}
								playCurrentTrack(secretPlayList, secretNumb);
							}
							if (score >= 1300) {
								saveHighScore();
								for (auto& music : gamePlayList) {
									music->stop();
								}
								for (auto& music : secretPlayList) {
									music->stop();
								}
								state = WIN;
								menuMusic.play();
								winAnimationTimer = 0.f;
							}
							// создаём новое яблоко
							bool placed = false;
							while (!placed) {
								apple.x = rand() % GRID_WIDTH;
								apple.y = rand() % GRID_HEIGHT;
								placed = true;
								for (auto& seg : snake) {
									if (seg == apple) { placed = false; break; }
								}
							}
						} else if (isSpecialAppleActive && newHead == specialApple) {
							score += 30;
							eatSound.play();
							isSpecialAppleActive = false;
							isSpeedBoostActive = true;
							speedBoostTimer = 1.5f;
							specialSpawnTimer = 0.f;
						}
						else {
							snake.pop_back();

						}
					}
				}
			}
		}
		window.clear(sf::Color(30, 30, 30));
		if (state == MENU) {
			sf::Text title("SNAKE", font, 100);
			title.setFillColor(sf::Color::Green);
			title.setStyle(sf::Text::Bold);
			title.setPosition(WINDOW_WIDTH / 2 - title.getLocalBounds().width / 2, 150);
			window.draw(title);

			sf::Text startText("Press ENTER or CLICK to start", font, 30);
			startText.setFillColor(sf::Color::White);
			startText.setPosition(WINDOW_WIDTH / 2 - startText.getLocalBounds().width / 2, 350);
			window.draw(startText);

			sf::Text exitText("Press ESC to Exit", font, 20);
			exitText.setFillColor(sf::Color::White);
			exitText.setPosition(WINDOW_WIDTH / 2 - exitText.getLocalBounds().width / 2, 400);
			window.draw(exitText);

			sf::Text musicText("Press 'C' to change the song", font, 20);
			musicText.setFillColor(sf::Color::White);
			musicText.setPosition(WINDOW_WIDTH / 2 - musicText.getLocalBounds().width / 2, 435);
			window.draw(musicText);
		}
		else if (state == PLAYING || state == GAME_OVER) {
			//рисуем клетки
			sf::RectangleShape cell(sf::Vector2f(CELL_SIZE - 1, CELL_SIZE - 1));
			cell.setFillColor(sf::Color(40, 40, 40));
			for (int x = 0;x < GRID_WIDTH;x++) {
				for (int y = 0;y < GRID_HEIGHT;y++) {
					cell.setPosition(x * CELL_SIZE, y * CELL_SIZE);
					window.draw(cell);
				}
			}
			//рисуем змейку
			if (secret) {
				rainbowTimer += deltaTime;
			}
			sf::RectangleShape snakecell(sf::Vector2f(CELL_SIZE - 1, CELL_SIZE - 1));
			sf::Color headColor(0, 200, 0);
			sf::Color tailColor(255, 20, 147);
			for (size_t i = 0;i < snake.size();i++) {
				sf::Color segmentColor;
				if (i == 0) {
					segmentColor = sf::Color::Green;
				}
				else if (secret) {
					float phase = i * 0.5f + rainbowTimer * 5.f;
					int r = (sin(phase) + 1.0f) * 127.5f;
					int g = (sin(phase + 2.094f) + 1.0f) * 127.5f;
					int b = (sin(phase + 4.188f) + 1.0f) * 127.5f;
					segmentColor = sf::Color(r, g, b);
				}
				else {

					float ratio = 0.0f;
					if (snake.size() > 1) {
						ratio = (float)i / (snake.size() - 1);
					}
					int r = headColor.r + (tailColor.r - headColor.r) * ratio;
					int g = headColor.g + (tailColor.g - headColor.g) * ratio;
					int b = headColor.b + (tailColor.b - headColor.b) * ratio;
					segmentColor = sf::Color(r, g, b);
				}
				snakecell.setFillColor(segmentColor);
				snakecell.setPosition(snake[i].x * CELL_SIZE, snake[i].y * CELL_SIZE);
				window.draw(snakecell);
				if (i == 0) {
					float headx = snake[i].x * CELL_SIZE;
					float heady = snake[i].y * CELL_SIZE;
					float eyeRadius = 4.0f;

					float eyeOffSetX1 = 0, eyeOffSetY1 = 0;
					float eyeOffSetX2 = 0, eyeOffSetY2 = 0;
					if (dir == RIGHT) {
						eyeOffSetX1 = 20, eyeOffSetY1 = 8;
						eyeOffSetX2 = 20, eyeOffSetY2 = 22;
					}
					else if (dir == LEFT) {
						eyeOffSetX1 = 10, eyeOffSetY1 = 8;
						eyeOffSetX2 = 10, eyeOffSetY2 = 22;
					}
					else if (dir == UP) {
						eyeOffSetX1 = 8, eyeOffSetY1 = 10;
						eyeOffSetX2 = 22, eyeOffSetY2 = 10;
					}
					else if (dir == DOWN) {
						eyeOffSetX1 = 8, eyeOffSetY1 = 20;
						eyeOffSetX2 = 22, eyeOffSetY2 = 20;
					}
					sf::CircleShape eye1(eyeRadius);
					eye1.setFillColor(sf::Color::Black);
					eye1.setPosition(headx + eyeOffSetX1 - eyeRadius, heady + eyeOffSetY1 - eyeRadius);
					window.draw(eye1);

					sf::CircleShape eye2(eyeRadius);
					eye2.setFillColor(sf::Color::Black);
					eye2.setPosition(headx + eyeOffSetX2 - eyeRadius, heady + eyeOffSetY2 - eyeRadius);
					window.draw(eye2);
				}
			}
			//рисуем яблоко
			sf::RectangleShape appleShape(sf::Vector2f(CELL_SIZE - 1, CELL_SIZE - 1));
			appleShape.setFillColor(sf::Color::Red);
			appleShape.setPosition(apple.x * CELL_SIZE, apple.y * CELL_SIZE);
			window.draw(appleShape);

			if (isSpecialAppleActive) {
				sf::RectangleShape specialShape(sf::Vector2f(CELL_SIZE - 1, CELL_SIZE - 1));
				specialShape.setFillColor(sf::Color::Blue);
				if (specialAppleTimer < 1.0f) {
					if ((int)(specialAppleTimer * 10) % 2 == 0){
						specialShape.setFillColor(sf::Color::Cyan);
					}
				}
				specialShape.setPosition(specialApple.x* CELL_SIZE, specialApple.y* CELL_SIZE);
					window.draw(specialShape);
			}
			for (const auto& p : particles) {
				sf::RectangleShape particleShape (sf::Vector2f(CELL_SIZE , CELL_SIZE ));
				particleShape.setFillColor(p.color);
				float px = p.position.x * CELL_SIZE;
				float py = p.position.y * CELL_SIZE;
				

				particleShape.setPosition(px + CELL_SIZE / 4.f, py + CELL_SIZE / 4.f);
				window.draw(particleShape);

			}

			//рисуем счёт
			sf::Text scoreText;
			scoreText.setFont(font);
			scoreText.setString("Score: " + std::to_string(score) + "| High Score: "+ std::to_string(highScore));
			scoreText.setCharacterSize(20);
			scoreText.setFillColor(sf::Color::White);
			scoreText.setPosition(10, 10);
			window.draw(scoreText);

			if (state == GAME_OVER) {
				sf::RectangleShape overlay(sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
				overlay.setFillColor(sf::Color(0, 0, 0, 150));
				window.draw(overlay);

				sf::Text goText("GAME OVER", font, 50);
				goText.setFillColor(sf::Color::Red);
				goText.setStyle(sf::Text::Bold);
				goText.setPosition(WINDOW_WIDTH / 2 - goText.getLocalBounds().width / 2, 200);
				window.draw(goText);

				sf::Text restartText("Press ENTER to restart", font, 25);
				restartText.setFillColor(sf::Color::White);
				restartText.setPosition(WINDOW_WIDTH / 2 - restartText.getLocalBounds().width / 2, 350);
				window.draw(restartText);

				sf::Text menuText("Press ESC for Menu", font, 20);
				menuText.setFillColor(sf::Color::White);
				menuText.setPosition(WINDOW_WIDTH / 2 - menuText.getLocalBounds().width / 2, 400);
				window.draw(menuText);
			}
		}// рисуем экран победы
		else if (state == WIN) {
			
			sf::RectangleShape overlay(sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
			overlay.setFillColor(sf::Color(0, 0, 0));
			window.draw(overlay);

			winAnimationTimer += deltaTime;
			float aimSpeed = 40.f;
			//текст поздравления
			sf::Text winText("YOU WON", font, 60);
			winText.setFillColor(sf::Color::Yellow);
			winText.setStyle(sf::Text::Bold);
			winText.setPosition(WINDOW_WIDTH / 2 - winText.getLocalBounds().width / 2, 100);
			window.draw(winText);

			if (winAnimationTimer > 0.5f) {
				float progress = std::min((winAnimationTimer - 0.5f) * 3.f, 1.0f);
				int alpha = (int)(progress * 255);
				float offsetX = (1.0f * progress);
				

				sf::Text congratsText("Congratulations! You have saved the SNAKE!", font, 25);
				congratsText.setFillColor(sf::Color(255, 255, 255, alpha));	
				congratsText.setPosition(WINDOW_WIDTH / 2 - congratsText.getLocalBounds().width / 2 + offsetX, 255);
				window.draw(congratsText);
			}
			
			if (winAnimationTimer > 4.0f) {
				float progress = std::min((winAnimationTimer - 4.0f) * 3.f, 1.0f);
				int alpha = (int)(progress * 255);
				float offsetX = (1.0f - progress) * -100.f;
				
				sf::Text statsText("Total deaths: " + std::to_string(deathCount), font, 27);
				statsText.setFillColor(sf::Color(255, 100, 100, alpha));
				statsText.setPosition(WINDOW_WIDTH / 2- statsText.getLocalBounds().width / 2 + offsetX, 320);
				window.draw(statsText);
			}
			if (winAnimationTimer > 7.0f) {
				float progress = std::min((winAnimationTimer - 7.0f) * 3.f, 1.0f);
				int alpha = (int)(progress * 255);
				float offsetX = (1.0f - progress) * -100.f;

				sf::Text devText("Created By Magamediym", font, 27);
				devText.setStyle(sf::Text::Bold);
				devText.setFillColor(sf::Color::Green);
				devText.setPosition(WINDOW_WIDTH / 2 - devText.getLocalBounds().width / 2 + offsetX, 390);
				window.draw(devText);
			}
			if (winAnimationTimer > 10.f) {
				float progress = std::min((winAnimationTimer - 10.f) * 3.f, 1.0f);
				int alpha = (int)(progress * 255);
				float offsetX = (1.0f - progress) * -100.f;

				sf::Text menuText("Press ENTER to return Main menu", font, 26);
				menuText.setFillColor(sf::Color(200, 200, 200, alpha));
				menuText.setPosition(WINDOW_WIDTH / 2 - menuText.getLocalBounds().width / 2 + offsetX, 500);
				window.draw(menuText);
			}

		}
		window.display();

	}


	return 0;
}