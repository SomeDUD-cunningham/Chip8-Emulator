#include <iostream>
#include <string>
#include <algorithm>
#include <array>
#include <cstdint>
#include <random>
#include <fstream>
#include <SDL3/SDL.h>


/* Note: This Chip - 8 uses the newer 8 opcodes, 
the older B opcodes(BNNN), and the newer FX65 and FX55 */ 

class CHIP8 {
public:
	uint8_t memory[4096]{}; // 4KB memory
	uint8_t display[64 * 32]{}; // 64x32 bit monochrome display (Declared in bytes since 1 bit cannot be declared)
	uint16_t PC{512}; // Program Counter (2 bytes)
	uint16_t I{}; // Index Register (2 bytes)
	uint16_t stack[16]{}; // Stack of 16 16-bit addresses 
	uint8_t delayTimer{}; // 8-bit delay timer
	uint8_t soundTimer{}; // 8-bit sound timer
	uint8_t registers[16]{}; // 16 8-bit registers (V0-VF)
	uint16_t SP = 0; // Stack Pointer



	//Font 
	std::array<uint8_t, 80> fontData = {
		0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
		0x20, 0x60, 0x20, 0x20, 0x70, // 1
		0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
		0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
		0x90, 0x90, 0xF0, 0x10, 0x10, // 4
		0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
		0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
		0xF0, 0x10, 0x20, 0x40, 0x40, // 7
		0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
		0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
		0xF0, 0x90, 0xF0, 0x90, 0x90, // A
		0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
		0xF0, 0x80, 0x80, 0x80, 0xF0, // C
		0xE0, 0x90, 0x90, 0x90, 0xE0, // D
		0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
		0xF0, 0x80, 0xF0, 0x80, 0x80  // F
	};

	// Keypad (Change this part later)
	uint8_t keyHeldF = 0xFF;
	uint8_t keyReleasedF = 0xFF;
	bool waitKeyF = false;
	bool keypadBool[16]{};


	std::random_device rd; // Random number generator here for C opcode
	std::mt19937 gen{rd()};

	
	// Fetch/decode/execute cycle
	void cycle()
	{
		// Fetch 
		uint8_t firstinstruction = memory[PC];
		uint8_t secondinstruction = memory[PC + 1];
		uint16_t instruction = (firstinstruction << 8) | secondinstruction;
		PC = PC + 2;

		// Decode (and Execute)
		// First Nibble Logic
		uint8_t firstNibble = static_cast<uint16_t>(instruction >> 12);

		// Second nibble logic
		uint16_t X = (static_cast<uint16_t>(instruction << 4 ) >> 12);

		// Third nibble logic
		uint16_t Y = (static_cast<uint16_t>(instruction << 8) >> 12);

		// Fourth nibble logic
		uint16_t N = (static_cast<uint16_t>(instruction << 12) >> 12);

		// Third and Fourth Nibble (8-bit immediate number) 
		uint16_t NN = (static_cast<uint16_t>(instruction << 8) >> 8);

		// Second, Third and Fourth Nibble (12-bit immediate memory address)
		uint16_t NNN = (static_cast<uint16_t>(instruction << 4) >> 4);


		// When implicitly written 0x0001 is the same as 0x1
		switch (firstNibble) {
		case 0x0:
			// Clear Screen
			if (instruction == 0x00E0)
			{
				for (int x = 0; x < 64; x++)
				{
					for (int y = 0; y < 32; y++)
					{
						display[y * 64 + x] = 0;
					}
				}
			}
			// Subroutine (Removes from top of stack)
			else if (instruction == 0x00EE)
			{
				SP = SP - 1;
				PC = stack[SP];
			}
			break;

		case 0x1:
			// Jumps to NNN
			PC = NNN;
			break;

		case 0x2:
			// Subroutine (Adds to top of stack)
			stack[SP] = PC;
			SP++;
			PC = NNN;
			break;

		case 0x3:
			// Skips if value at VX == NN
			if (registers[X] == NN)
			{
				PC += 2;
			}
			break;

		case 0x4:
			// Skips if value at VX =/= NN
			if (registers[X] != NN)
			{
				PC += 2;
			}
			break;

		case 0x5:
			// Skips if value at VX == value at VY
			if (registers[X] == registers[Y])
			{
				PC += 2;
			}
			break;

		case 0x6:
			// Set NN to VX
			registers[X] = NN;
			break;

		case 0x7:
			// Add NN to VX
			registers[X] = registers[X] + NN;
			break;

		case 0x8:
			if (N == 0x0) // Set
			{
				registers[X] = registers[Y];
			}
			else if (N == 0x1) // Binary OR
			{
				registers[X] = registers[X] | registers[Y];
			}
			else if (N == 0x2) // Binary AND
			{
				registers[X] = registers[X] & registers[Y];
			}
			else if (N == 0x3) // Logical XOR
			{
				registers[X] = registers[X] ^ registers[Y];
			}
			else if (N == 0x4) // Add
			{
				uint16_t tmpCheck = registers[X] + registers[Y];
				registers[X] = registers[X] + registers[Y];
				if (tmpCheck > 255)
				{
					registers[15] = 1;
				}
				else
				{
					registers[15] = 0;
				}
			}
			else if (N == 0x5) // Subtract VX - VY
			{
				if (registers[X] >= registers[Y])
				{
					registers[15] = 1;
				}
				else if (registers[X] < registers[Y])
				{
					registers[15] = 0;
				}
				registers[X] = registers[X] - registers[Y];
			}
			else if (N == 0x7) // Subtract VY - VX
			{
				if (registers[Y] >= registers[X])
				{
					registers[15] = 1;
				}
				else if (registers[Y] < registers[X])
				{
					registers[15] = 0;
				}
				registers[X] = registers[Y] - registers[X];
			}
			// 8XY6 and 8XYE there are two implementations, this is using the modern version
			else if (N == 0x6) // Shifted the value in VX 1 bit rightwards
			{
				if (((registers[X] << 7) & 0x00F0) >> 7 == 1)
				{
					registers[15] = 1;
				}
				else
				{
					registers[15] = 0;
				}
				registers[X] = (registers[X] >> 1);
			}
			else if (N == 0xE) // Shifted the value in VX 1 bit leftwards
			{
				if ((registers[X] >> 7) == 1)
				{
					registers[15] = 1;
				}
				else
				{
					registers[15] = 0;
				}
				registers[X] = (registers[X] << 1) & 0x00FF;
			}
			break;

		case 0x9:
			// Skips if value at VX =/= value at VY
			if (registers[X] != registers[Y])
			{
				PC += 2;
			}
			break;

		case 0xA:
			// Set index register I to value NNN
			I = NNN;
			break;

		case 0xB:
			// BNNN has two implementations, this is the older one
			PC = NNN + registers[0];
			break;

		case 0xC:
		{
			// Random
			std::uniform_int_distribution<int> range(0, 255);
			int random_num = range(gen);
			registers[X] = random_num & NN;
			break;
		}

		case 0xD:
		{
			// Display/draw
			uint16_t X_Coordinate = registers[X] % 64;
			uint16_t Y_Coordinate = registers[Y] % 32;
			registers[15] = 0;

			for (uint16_t i = 0; i < N; i++)
			{
				if (Y_Coordinate >= 32)
				{
					break;
				}
				uint8_t spriteRow = memory[I + i];

				uint16_t column = 0;
				while (column < 8)
				{
					if (X_Coordinate >= 64)
					{
						break;
					}
					uint8_t spriteRowTmp = (static_cast<uint8_t>(spriteRow << column) >> 7);
					if (spriteRowTmp == 1 && display[Y_Coordinate * 64 + X_Coordinate] == 1)
					{
						display[Y_Coordinate * 64 + X_Coordinate] = 0;
						registers[15] = 1;
					}
					else if (spriteRowTmp == 1 && display[Y_Coordinate * 64 + X_Coordinate] == 0)
					{
						display[Y_Coordinate * 64 + X_Coordinate] = 1;
					}
					column++;
					X_Coordinate++;
				}
				X_Coordinate = registers[X] % 64;
				Y_Coordinate++;
			}
			break;
		}

		case 0xE:
			// Skip if key 
			if (Y == 0x9 && N == 0xE)
			{
				if (keypadBool[registers[X] & 0x0F])
				{
					PC += 2;
				}
			}
			else if (Y == 0xA && N == 0x1) 
			{
				if (!keypadBool[registers[X] & 0x0F])
				{
					PC += 2;
				}
			}
				break;

		case 0xF:
			// Timers
			if (Y == 0x0 && N == 0x7)
			{
				registers[X] = delayTimer;
			}
			else if (Y == 0x1 && N == 0x5)
			{
				delayTimer = registers[X];
			}
			else if (Y == 0x1 && N == 0x8)
			{
				soundTimer = registers[X];
			}

			// Add to index
			else if (Y == 0x1 && N == 0xE)
			{
				I += registers[X];
			}

			// Get key
			else if (Y == 0x0 && N == 0xA)
			{
				waitKeyF = true;
				PC -= 2;
				if (keyReleasedF != 0xFF)
				{
					registers[X] = keyReleasedF;
					keyHeldF = 0xFF;
					keyReleasedF = 0xFF;
					PC += 2;
					waitKeyF = false;
				}	
			}

			// Font character
			else if (Y == 0x2 && N == 0x9)
			{
				uint16_t fontSpriteStart = registers[X];
				I = 0x050 + (5 * fontSpriteStart);
			}

			// Binary-coded decimal conversion
			else if (Y == 0x3 && N == 0x3)
			{
				uint8_t number = registers[X];
				uint8_t hundreds = number / 100;
				uint8_t tens = (number / 10) % 10;
				uint8_t ones = number % 10;
				memory[I] = hundreds;
				memory[I + 1] = tens;
				memory[I + 2] = ones;
			}

			// Store and load memory (modern implementation is done here)
			else if (Y == 0x5 && N == 0x5)
			{
				for (int i = 0; i <= X; i++)
				{
					memory[I + i] = registers[i];
				}
			}
			else if (Y == 0x6 && N == 0x5)
			{
				for (int i = 0; i <= X; i++)
				{
					registers[i] = memory[I + i];
				}
			}
			break;
		}
	}

	
};


int main(int argc, char* argv[])
{
	// Initialises Chip8
	CHIP8 chip8;

	// Input 
	if (argc < 2)
	{
		std::cout << "Needs a ROM loaded in";
		return 1;
	}


	std::ifstream file(argv[1], std::ios::binary);

	/* A byte is read from the file, then is transfered to char byte 
	(which is loaded onto a specific memory byte), then goes to the next byte */
	char byte;
	char* ptrByte = &byte;
	int counter = 0;

	while (file.read(ptrByte, 1))
	{
		chip8.memory[512 + counter] = byte;
		counter++;
	}


	// Adds the fontdata to memory
	for (int fontCount = 0; fontCount < 80; fontCount++)
	{
		chip8.memory[0x050 + fontCount] = chip8.fontData[0 + fontCount];
	}

	// Initialises SDL3
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) == false) 
	{
		return 1; 	// Early exit on error
	}

	// Initialises the screen (640 x 320 p), sets parameters for delay timer
	SDL_Window* window = SDL_CreateWindow("Chip-8 Emulator", 640, 320, SDL_WINDOW_RESIZABLE);
	SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);


	// Sets logic at 64 x 32, even though it is 640 x 320 p
	SDL_SetRenderLogicalPresentation(renderer, 64, 32, SDL_LOGICAL_PRESENTATION_LETTERBOX);


	// This is standard for Chip8, this keymap binds the letters corresponding to the Chip8 pad
	constexpr SDL_Scancode Keymap[16] = {
		SDL_SCANCODE_X, // 0x0
		SDL_SCANCODE_1, // 0x1
		SDL_SCANCODE_2, // 0x2
		SDL_SCANCODE_3, // 0x3
		SDL_SCANCODE_Q, // 0x4
		SDL_SCANCODE_W, // 0x5
		SDL_SCANCODE_E, // 0x6
		SDL_SCANCODE_A, // 0x7
		SDL_SCANCODE_S, // 0x8
		SDL_SCANCODE_D, // 0x9
		SDL_SCANCODE_Z, // 0xA
		SDL_SCANCODE_C, // 0xB
		SDL_SCANCODE_4, // 0xC
		SDL_SCANCODE_R, // 0xD
		SDL_SCANCODE_F, // 0xE
		SDL_SCANCODE_V  // 0xF
	};

	// Initialises 60 HZ
	constexpr Uint64 NS_IN_SECOND = 1'000'000'000ULL;
	constexpr Uint64 PERIOD_INTERVAL = NS_IN_SECOND / 60;
	uint64_t Accumulator = 0;
	uint64_t GeneralAccumulator = 0;
	

	// Initialised to 0xFF since this indicates no key is pressed
	// F opcodes must be pressed down then up, E opcodes are just pressed, F opcodes does not need to match, E needs to match
	chip8.keyHeldF = 0xFF;
	chip8.keyReleasedF = 0xFF;

	SDL_Event event;
	bool running = true;

	// Initialises Audio from SDL3 (Taken from libsdl examples)
	SDL_AudioStream* stream{};
	int current_sine_sample = 0;
	SDL_AudioSpec spec;
	int minimum_audio = (8000 * sizeof(float)) / 2;

	spec.channels = 1;
	spec.format = SDL_AUDIO_F32;
	spec.freq = 8000;

	stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);


	// Initialised last time here to prevent time buffers
	uint64_t lastTime = SDL_GetTicksNS();

	while (running)
	{
		uint64_t currentTime = SDL_GetTicksNS();

		// Checker to make sure the code isnt too fast
		GeneralAccumulator = GeneralAccumulator + currentTime - lastTime;
		
		if (GeneralAccumulator >= PERIOD_INTERVAL)
		{
			GeneralAccumulator = 0;
			
			// Cycles i times (the higher the number, the faster the speed)
			for (int i = 0; i < 10; i++)
			{
				// Starts the fetch/decode loop
				chip8.cycle();
			}

			// Sets color to black, then makes the screen black
			SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
			SDL_RenderClear(renderer);

			// Sets color to white 
			SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
			
			// Looks at whether each part in array is 1, then sets it to white
			for (int x = 0; x < 64; x++)
			{
				for (int y = 0; y < 32; y++)
				{
					if (chip8.display[y * 64 + x] == 1)
					{
						SDL_RenderPoint(renderer, (float)x, (float)y);
					}
				}
			}
			// Renders the change from for loop
			SDL_RenderPresent(renderer);
		}


		// Key pressing logic here
		while (SDL_PollEvent(&event))
		{
			if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
			{
				for (int i = 0; i < 16; i++)
				{
					if (Keymap[i] == event.key.scancode)
					{
						chip8.keypadBool[i] = true;
						if (chip8.waitKeyF == true && chip8.keyHeldF == 0xFF)
						{
							chip8.keyHeldF = i;
						}
					}
				}
			}
			if (event.type == SDL_EVENT_KEY_UP)
			{
				for (int i = 0; i < 16; i++)
				{
					if (Keymap[i] == event.key.scancode)
					{
						chip8.keypadBool[i] = false;
						if (chip8.keyHeldF == i && chip8.waitKeyF == true)
						{
							chip8.keyReleasedF = i;
						}
					}
				}

			}
			if (event.type == SDL_EVENT_QUIT)
			{
				running = false;
			}
		}	


		// Delay timer
		currentTime = SDL_GetTicksNS();
		Accumulator += currentTime - lastTime;

		if (Accumulator >= PERIOD_INTERVAL)
		{
			if (chip8.delayTimer > 0)
			{
				chip8.delayTimer--;
			}

			if (chip8.soundTimer > 0)
			{
				// beep
				if (SDL_GetAudioStreamQueued(stream) < minimum_audio) {
					static float samples[512];  /* this will feed 512 samples each frame until we get to our maximum. */
					int i;

					// generates a 440Hz pure tone 
					for (i = 0; i < SDL_arraysize(samples); i++) {
						const int freq = 440;
						const float phase = current_sine_sample * freq / 8000.0f;
						samples[i] = SDL_sinf(phase * 2 * SDL_PI_F) * 0.25f;
						current_sine_sample++;
					}

					current_sine_sample %= 8000;

					SDL_PutAudioStreamData(stream, samples, sizeof(samples));
				}
				SDL_ResumeAudioStreamDevice(stream);
				chip8.soundTimer--;
			}
			else if (chip8.soundTimer <= 0)
			{
				SDL_ClearAudioStream(stream);
			}
			Accumulator = 0;
		}
		lastTime = currentTime;
	}

	// Explicitly destroys renderer, audio stream and window to be safe
	SDL_DestroyAudioStream(stream);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}





