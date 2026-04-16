/* typinggame.
 *
 * Similar (and actually based off of) Bisqwit's wspeed typing game featured in
 * one of his videos. */

#include <SDL2/SDL.h>
#include <cstdio>
#include <string>
#include <vector>
#include <chrono>
#include <algorithm>
#include <unordered_map>

#include "text.hh"

// Music.
// extern unsigned char music_wav[];
// const extern unsigned music_len;

// Word lists.
const char* words_en[] = {
#include "words_en.hh"
};

const char* words_cpp[] = {
#include "words_cpp.hh"
};

// Meta word list.
const char* const* metawordlist[] = {
	(const char* const*)&words_en,
	(const char* const*)&words_cpp
};

const char* optionnames[] = {
	"English",
	"C++",
};

const std::size_t metawordlist_length = sizeof(metawordlist) / sizeof(metawordlist[0]);

// Type containing information about a word.
struct Word
{
	float x, y;
	std::string str;
};

// Calculate width of string.
std::size_t calculateWidth(const std::string& s, int scalex = 1)
{
	std::size_t width = 0;
	for (char c : s)
	{
		width += text::width(c) * scalex;
	}
	return width;
}

// Main function.
int main(int argc, char** argv)
{
	// Variables/constants.
	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	const unsigned winWidthChars = 80;
	const unsigned winHeightChars = 25;
	const unsigned charScalex = 1;
	const unsigned charScaley = 1;
	const unsigned winWidthPixels = winWidthChars * text::width() * charScalex;
	const unsigned winHeightPixels = winHeightChars * text::height() * charScaley;
	const float wordSpeed = 50.0f;
	const std::chrono::duration<std::intmax_t, std::milli> durationPauseChange(1000);
	const std::string inputPrompt = "input> ";
	const std::string cursorString = "_";
	std::uintmax_t gameTime = 0; // in seconds.
#ifdef DO_MUSIC
	struct WavLenBuf_t
	{
		SDL_AudioSpec spec;
		SDL_AudioDeviceID dev;
		std::uint8_t* buf = nullptr;
		std::uint32_t len = 0;
		std::size_t position = 0;
	} wav;
	bool doMusic = !(argc > 1 && strcmp(argv[1], "no-music") == 0);
#endif
	// SDL_RWops* music_rwops;
	
	// Game variables.
	std::vector<Word> currentWords;
	auto sinceLastChange = std::chrono::system_clock::now() - durationPauseChange;
	std::string inputString = "";
	unsigned cursor = 0;
	std::size_t score = 0;

	// Seed the random number generator.
	std::srand(time(nullptr));

	// Verify font.
	if (!text::verifyFont())
	{
		SDL_Log("Font is dirty.\n");
		std::exit(EXIT_FAILURE);
	}

	// Initialise SDL.
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0)
	{
		SDL_Log("SDL_Init: %s\n", SDL_GetError());
		std::exit(EXIT_FAILURE);
	}

#ifdef DO_MUSIC
	// Load music.
	if (doMusic)
	{
		if (!SDL_LoadWAV("music.wav", &wav.spec, &wav.buf, &wav.len))
		{
			SDL_Log("SDL_LoadWAV_RW: %s\n", SDL_GetError());
			std::exit(EXIT_FAILURE);
		}

		// Set the audio spec stuff.
		wav.spec.userdata = (void*)&wav;
		wav.spec.callback = [](void* userdata, Uint8* stream, int len) -> void
		{
			WavLenBuf_t& wav = *(WavLenBuf_t*)userdata;

			if (wav.position >= (unsigned)wav.len)
			{
				wav.position = 0;
			}

			len = (unsigned)len > wav.len ? wav.len : len;

			SDL_memcpy(stream, wav.buf + wav.position, len);
			
			wav.position += len;
		};

		// Open an audio device.
		wav.dev = SDL_OpenAudioDevice(nullptr, 0, &wav.spec, &wav.spec, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);

		// Error-checking.
		if (!wav.dev)
		{
			SDL_Log("SDL_OpenAudioDevice: %s\n", SDL_GetError());
			std::exit(EXIT_FAILURE);
		}

		// Play the audio device.
		SDL_PauseAudioDevice(wav.dev, 0);
	}
#endif
	
	// Create a window.
	window = SDL_CreateWindow("Typing Speed Game", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, winWidthPixels, winHeightPixels, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);

	// Error checking.
	if (!window)
	{
		SDL_Log("SDL_CreateWindow: %s\n", SDL_GetError());
		std::exit(EXIT_FAILURE);
	}

	// Create a renderer.
	renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED);

	// Error checking.
	if (!renderer)
	{
		SDL_Log("SDL_CreateRenderer: %s\n", SDL_GetError());
		std::exit(EXIT_FAILURE);
	}

	// Gameloop.
	while (true)
	{
	startGame:
		// Declare and define variables.
		SDL_Event event;
		SDL_Rect rect;
		char stringbuf[0x80];
		std::size_t selected_option = 0;

		// Ask for a language.
		while (true)
		{
			while (SDL_PollEvent(&event))
			{
				if (event.type == SDL_QUIT)
				{
					goto end;
				}
				else if (event.type == SDL_WINDOWEVENT)
				{
					if (event.window.event == SDL_WINDOWEVENT_RESIZED)
					{
						int newWidth = event.window.data1;
						int newHeight = event.window.data2;
						SDL_RenderSetScale(renderer, (float)newWidth / winWidthPixels, (float)newHeight / winHeightPixels);
					}
				}
				else if (event.type == SDL_KEYDOWN)
				{
					switch (event.key.keysym.sym)
					{
						case SDLK_UP:
						if (selected_option) {
							--selected_option;
						} break;
						case SDLK_DOWN: { ++selected_option; } break;
						case SDLK_RETURN: { goto selectSeconds; } break;
						default: break;
					}
				}
			}

			// Clamp the selected option.
			if (selected_option >= metawordlist_length)
			{
				selected_option = metawordlist_length - 1;
			}

			// Clear the screen.
			SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			SDL_RenderClear(renderer);

			// Draw the menu title.
			text::drawText(renderer, 0, 0, "Select a language. UP/DOWN arrows to move cursor, ENTER/RETURN to select", charScalex, charScaley, 0xff7f00ff);

			// Draw the background of the selected option.
			rect = { 0, (int)((selected_option + 1) * text::height() * charScaley), (int)winWidthPixels, (int)(text::height() * charScaley) };
			SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);
			SDL_RenderFillRect(renderer, &rect);

			// Draw options.
			for (std::size_t i = 0; i < metawordlist_length; ++i)
			{
				text::drawText(renderer, 0, (i + 1) * text::height() * charScaley, optionnames[i], charScalex, charScaley);
			}

			// Display to user.
			SDL_RenderPresent(renderer);
		}

selectSeconds:
		// Ask for the number of seconds to play.
		inputString = "0";
		
		while (true)
		{
			while (SDL_PollEvent(&event))
			{
				if (event.type == SDL_QUIT)
				{
					goto end;
				}
				else if (event.type == SDL_WINDOWEVENT)
				{
					if (event.window.event == SDL_WINDOWEVENT_RESIZED)
					{
						int newWidth = event.window.data1;
						int newHeight = event.window.data2;
						SDL_RenderSetScale(renderer, (float)newWidth / winWidthPixels, (float)newHeight / winHeightPixels);
					}
				}
				else if (event.type == SDL_KEYDOWN)
				{
					switch (event.key.keysym.sym)
					{
						case SDLK_0: case SDLK_1: case SDLK_2: case SDLK_3:
						case SDLK_4: case SDLK_5: case SDLK_6: case SDLK_7:
						case SDLK_8: case SDLK_9:
						{
							inputString += SDL_GetKeyName(event.key.keysym.sym);
						} break;
						case SDLK_BACKSPACE:
						{
							if (inputString.length())
							{
								inputString.pop_back();
							}
						} break;
						case SDLK_RETURN:
						if (inputString.size() && std::stoull(inputString))
						{
							goto startMainGame;
						} break;
						case SDLK_ESCAPE: { goto startGame; } break;
						default: break;
					}
				}
			}

			// Clear the screen.
			SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			SDL_RenderClear(renderer);

			// Draw the menu title.
			text::drawText(renderer, 0, 0, "Type in the number of seconds to play. ESC to go back to the first menu.", charScalex, charScaley, 0xff7f00ff);

			// Draw the input string.
			text::drawText(renderer, 0, text::height() * charScaley, "Seconds: " + inputString + cursorString, charScalex, charScaley);

			// Display to user.
			SDL_RenderPresent(renderer);
		}
		
startMainGame:
		if (inputString.size() == 0)
		{
			gameTime = 0;
		}
		else
		{
			gameTime = std::stoull(inputString);
		}
		currentWords.clear();
		sinceLastChange = std::chrono::system_clock::now() - durationPauseChange;
		inputString.clear();
		cursor = 0;
		score = 0;
		const auto stopwatchStart = std::chrono::system_clock::now();
		// words = (const char**)&words_cpp;
		const char* const* words = metawordlist[selected_option];
		const std::size_t words_length = [&]()
		{
			std::size_t i = 0;
			for (; words[i]; ++i) { }
			return i;
		}();
		const std::chrono::duration<std::intmax_t> stopwatchDuration(gameTime);
		
		// Main game.
		auto tp1 = std::chrono::system_clock::now();
		while (true)
		{
			// Variables/constants.
			const int bottomLine = winHeightPixels - text::height() * charScaley;
			auto rightNow = std::chrono::system_clock::now();
			
			// Calculate frame delta.
			auto tp2 = std::chrono::system_clock::now();
			double delta = std::chrono::duration<double>(tp2 - tp1).count(); // In seconds.
			tp1 = tp2;
			
			// Respond to events.
			while (SDL_PollEvent(&event))
			{
				if (event.type == SDL_QUIT)
				{
					goto end;
				}
				else if (event.type == SDL_WINDOWEVENT)
				{
					if (event.window.event == SDL_WINDOWEVENT_RESIZED)
					{
						int newWidth = event.window.data1;
						int newHeight = event.window.data2;
						SDL_RenderSetScale(renderer, (float)newWidth / winWidthPixels, (float)newHeight / winHeightPixels);
					}
				}
				else if (event.type == SDL_KEYDOWN)
				{
					char c = (char)event.key.keysym.sym;
					if ((!(event.key.keysym.mod & KMOD_CTRL) && c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-') // Text.
					{
						// Insert a character to the input string and increment the cursor.
						if (event.key.keysym.mod & KMOD_SHIFT) // Shift key modifier.
						{
							c = (char)std::toupper((unsigned char)c); // To uppercase.
							if (c == '-')
							{
								c = '_';
							}
						}
						inputString.insert(cursor, 1, c);
						++cursor;
					}
					else
					{
						switch (event.key.keysym.sym)
						{
							case SDLK_ESCAPE: // Escape.
							{
								// Clear input string and bring the cursor home.
								inputString.clear();
								cursor = 0;
							} break;
							case SDLK_LEFT: // Left arrow.
							{
								if (cursor)
								{
									--cursor;
								}
							} break;
							case SDLK_RIGHT: // Right arrow.
							{
								++cursor;
								// Clamp the range of the cursor from 0 to the size of the input string.
								if (cursor > inputString.size())
								{
									cursor = inputString.size();
								}
							} break;
							case SDLK_SPACE: case SDLK_RETURN: // Space, enter/return.
							{
								// Convert input string to lowercase.
								// std::transform(inputString.begin(), inputString.end(), inputString.begin(), [](const char& ch) { return ::tolower((unsigned char)ch); });
								// Clear all words that match the input string.
								auto filteredEnd = std::remove_if(currentWords.begin(), currentWords.end(), [&](const Word& w) { return w.str == inputString; });
								if (currentWords.end() == filteredEnd)
								{
									// Incorrect.
									// SDL_Log("incorrect %s!", inputString.c_str());
								}
								else
								{
									// Correct.
									// SDL_Log("correct %s!", inputString.c_str());
									// Clear all words that match the input string.
									currentWords.erase(filteredEnd, currentWords.end());
									// Increase score.
									score += inputString.length();
								}
								// Clear input string and bring the cursor home.
								inputString.clear();
								cursor = 0;
							} break;
							case SDLK_BACKSPACE: // Backspace.
							if (cursor) {
								--cursor;
								inputString.erase(cursor, 1);
							} break;
							case SDLK_DELETE: // Delete.
							{
								inputString.erase(cursor, 1);
							} break;
							case SDLK_HOME: // Home.
							{
								cursor = 0;
							} break;
							case SDLK_END: // End.
							{
								cursor = inputString.size();
							} break;
							default: break;
						} // Switch.
					} // else.
				} // else if.
			} // Respond to events.

			// Load a word.
			if (sinceLastChange + durationPauseChange < rightNow)
			{
				// Update the last time a word was added.
				sinceLastChange = rightNow;
				// Generate a random word from the word list.
				std::string random_word = words[std::rand() % words_length];
				// Convert random word to lowercase.
				// std::transform(random_word.begin(), random_word.end(), random_word.begin(), [](const char& c) { return ::tolower((unsigned char)c); });
				// Generate a random y-coordinate for the word.
				int ycoord = std::abs((long)(std::rand() % (winHeightChars - 1))) * text::height();
				while ([&]()
					{
						for (const auto& word : currentWords)
						{
							if (word.x > winWidthPixels - (calculateWidth(word.str, charScalex) + text::width(' ') + charScalex))
								if (ycoord == (int)word.y)
								{
									return true;
								}
						}
						return false;
					}())
				{
					ycoord = (std::rand() % (winHeightChars - 1)) * (text::height() * charScaley);
				}
				// Append the word to the list of visible words.
				currentWords.push_back({ (float)winWidthPixels, (float)ycoord, random_word });
			}

			// Move the text.
			for (auto& word : currentWords)
			{
				word.x -= wordSpeed * charScalex * delta;
			}

			// Remove the text that is no longer visible.
			for (auto it = currentWords.begin(); it != currentWords.end(); ++it)
			{
				if (it->x < -(std::intmax_t)calculateWidth(it->str, charScalex))
				{
					currentWords.erase(it);
					--it;
				}
			}

			// Clear screen.
			SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			SDL_RenderClear(renderer);

			// Display the words.
			for (const auto& word : currentWords)
			{
				text::drawText(renderer, word.x, word.y, word.str, charScalex, charScaley);
			}

			// Display the prompt, the inputted string, and the cursor.
			// text::drawText(renderer, 0, bottomLine, inputPrompt + inputString + cursorString, charScalex, charScaley, 0xff7f00ff);

			// Display a prompt.
			text::drawText(renderer, 0, bottomLine, inputPrompt, charScalex, charScaley, 0xff7f00ff);

			// Display the inputted string.
			text::drawText(renderer, calculateWidth(inputPrompt, charScalex), bottomLine, inputString, charScalex, charScaley, 0xff7f00ff);

			// Display the cursor.
			text::drawText(renderer, calculateWidth(inputPrompt, charScalex) + cursor * text::width() * charScalex, bottomLine, cursorString, charScalex, charScaley, 0xff7f00ff);

			// Display how much time is left.
			std::snprintf(stringbuf, sizeof(stringbuf), "%jd seconds remaining", (std::intmax_t)std::chrono::duration<float>(stopwatchStart + stopwatchDuration - rightNow).count());
			text::drawText(renderer, winWidthPixels - calculateWidth(stringbuf), bottomLine, stringbuf, charScalex, charScaley, 0xff7f00ff);

			// Display to the user.
			SDL_RenderPresent(renderer);

			// Check the stopwatch.
			if (stopwatchStart + stopwatchDuration < rightNow)
			{
				break;
			}
		}

		// End of game.

		// Clear the event stack.
		SDL_PumpEvents();
		while (true)
		{
			// Clear screen.
			SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			SDL_RenderClear(renderer);
			
			// Display a message.
			std::snprintf(stringbuf, sizeof(stringbuf), "Your score is: %zu", score);
			text::drawText(renderer, 0, 0, stringbuf, charScalex, charScaley);
			text::drawText(renderer, 0, text::height() * charScaley, "Press ^C (Control-C) to play again.", charScalex, charScaley);

			// Display to the user.
			SDL_RenderPresent(renderer);

			// Check for events.
			while (SDL_PollEvent(&event))
			{
				if (event.type == SDL_QUIT)
				{
					goto end;
				}
				else if (event.type == SDL_KEYDOWN)
				{
					if (event.key.keysym.sym == SDLK_c && event.key.keysym.mod & KMOD_CTRL)
					{
						goto startGame;
					}
				}
				else if (event.type == SDL_WINDOWEVENT)
				{
					if (event.window.event == SDL_WINDOWEVENT_RESIZED)
					{
						int newWidth = event.window.data1;
						int newHeight = event.window.data2;
						SDL_RenderSetScale(renderer, (float)newWidth / winWidthPixels, (float)newHeight / winHeightPixels);
					}
				}
			}
		}
	}

end:
	// Clean up and exit.
	SDL_DestroyWindow(window);
	SDL_DestroyRenderer(renderer);
#ifdef DO_MUSIC
	if (doMusic) { SDL_CloseAudioDevice(wav.dev);
	               SDL_FreeWAV(wav.buf); }
#endif
	SDL_Quit();
	return EXIT_SUCCESS;
}
