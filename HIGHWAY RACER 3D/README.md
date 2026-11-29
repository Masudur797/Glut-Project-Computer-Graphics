
# 🏎️ Highway Racer 3D – Ultimate Edition

![Language](https://img.shields.io/badge/Language-C++-00599C?style=for-the-badge&logo=cplusplus)
![OpenGL](https://img.shields.io/badge/Graphics-OpenGL-5586A4?style=for-the-badge&logo=opengl)
![GLUT](https://img.shields.io/badge/Toolkit-GLUT-orange?style=for-the-badge)
![IDE](https://img.shields.io/badge/IDE-Code::Blocks-blue?style=for-the-badge)
![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?style=for-the-badge)

## 📖 Project Overview

Highway Racer 3D – Ultimate Edition is an interactive 3D endless car racing game developed using C++, OpenGL and GLUT.

The project demonstrates fundamental and advanced computer graphics concepts through real-time animation, interactive gameplay, 3D object modeling, dynamic lighting and AI-controlled traffic.

Players navigate a curved highway, avoid obstacles, collect coins, manage fuel and health, and use Nitro Boost to achieve the highest possible score.


## ✨ Key Features

### Graphics and Environment

- Custom 3D sports car model
- Curved and endless highway
- Mountain and forest environment
- River bridges and mountain tunnels
- Day and night modes
- Dynamic lighting and headlights
- Car shadows
- Atmospheric fog
- Animated wheels and collectibles

### Gameplay

- AI-controlled traffic
- Automatic traffic lane changing
- Collision detection
- Road obstacles
- Nitro Boost system
- Coin collection
- Fuel management
- Health and damage system
- Progressive difficulty levels
- Persistent high score saving
- Sound effects and car horn

### User Interface

- Interactive start menu
- Car selection menu with five color options
- Rotating 3D car preview
- Digital speedometer
- Health, fuel and Nitro indicators
- Score and level display
- Pause and resume system
- Game over screen
- Keyboard and mouse interaction

## 🎮 Game Controls

| Key | Action |

| Up Arrow / W | Increase Speed |
| Down Arrow / S | Decrease Speed |
| Left Arrow / A | Move Left |
| Right Arrow / D | Move Right |
| Space | Activate Nitro Boost |
| C | Change Camera View |
| N | Toggle Day / Night Mode |
| H | Car Horn |
| M | Toggle Sound |
| P | Pause / Resume |
| R | Restart Game |
| Enter | Confirm Selection |
| ESC | Main Menu / Exit |

## 📷 Camera Modes

The game supports four different camera perspectives:

1. Third-Person Chase Camera
2. Driver / Hood Camera
3. Top View Camera
4. Side View Camera

Press `C` to switch between camera modes.

## 💰 Scoring and Power-Ups

| Item | Reward |
|---|---|
| Gold Coin | +25 Score |
| Fuel Canister | +35% Fuel |
| Health Box | +30% Health |
| Nitro Canister | +45% Nitro |
| Distance Travelled | Additional Score |

The difficulty increases as the player's score and level increase.

The game ends when the player's health or fuel reaches zero.

## 🛠️ Technologies Used

- C++
- OpenGL
- GLUT / FreeGLUT
- GLU
- Windows Multimedia API
- Code::Blocks IDE
- GNU GCC Compiler

## 🧠 Computer Graphics Concepts

| Concept | Implementation |
|---|---|
| Translation | Object and vehicle movement |
| Rotation | Wheels, coins and car preview |
| Scaling | 3D object modeling |
| Perspective Projection | 3D environment rendering |
| Orthographic Projection | Menus and game HUD |
| Ambient Lighting | Environmental illumination |
| Diffuse Lighting | Surface illumination |
| Specular Lighting | Reflective surfaces |
| Spotlight | Vehicle headlights |
| Alpha Blending | Shadows and transparent panels |
| Depth Testing | 3D object visibility |
| Double Buffering | Smooth animation |
| Trigonometry | Curved highway generation |
| Collision Detection | Vehicle and obstacle interaction |
| Timer Functions | Real-time game updates |
| File Handling | High score storage |
| Event Handling | Keyboard and mouse controls |
| Artificial Intelligence | Traffic movement and lane changing |


## ⚙️ Installation and Setup

### Requirements

- Windows Operating System
- Code::Blocks IDE
- GNU GCC / MinGW Compiler
- OpenGL and GLUT / FreeGLUT installed

### Steps

1. Clone the repository:

```bash
git clone https://github.com/Masudur797/Glut-Project-Computer-Graphics.git
```

2. Open the `HIGHWAY RACER 3D` folder.

3. Open `HIGHWAY RACER 3D.cbp` in Code::Blocks.

4. Navigate to:

   Project > Build Options > Linker Settings

5. Add the following libraries:

```text
freeglut
opengl32
glu32
winmm
```

6. Enable C++11 under Other Compiler Options:

```text
-std=c++11
```

7. Save the project and press `F9` to Build and Run.

---

## 📁 Project Structure

```text

HIGHWAY RACER 3D/
│
├── main.cpp
├── HIGHWAY RACER 3D.cbp
├── README.md
└── highscore.txt (generated at runtime)
```
## 🖼️ Screenshots
### Main Menu
<img width="1888" height="1002" alt="Screenshot 2026-11-28 033108" src="https://github.com/user-attachments/assets/22c12c86-2c5a-491d-a470-8778fec71fc1" />
### Car Selection
<img width="1801" height="990" alt="Screenshot 2026-11-28 033123" src="https://github.com/user-attachments/assets/f9c1788f-f9d2-444a-a5be-8e8af21d256f" />
### 3D Racing Gameplay
<img width="1906" height="996" alt="Screenshot 2026-11-28 033207" src="https://github.com/user-attachments/assets/56558a7a-e40b-4ce2-b87b-688da6a513df" />
### Night Mode
<img width="1895" height="1004" alt="Screenshot 2026-11-28 033319" src="https://github.com/user-attachments/assets/dfd1bc53-4e5a-4409-8576-894169ea9d25" />
### Advanced Camera View
<img width="1895" height="1002" alt="Screenshot 2026-11-28 033400" src="https://github.com/user-attachments/assets/03d0cd01-d25e-48f7-96bb-c746b602bef0" />



## 🚀 Future Improvements

- Realistic vehicle physics
- Multiple racing maps
- Advanced weather system
- Engine sound simulation
- Police chase mode
- Multiplayer racing
- Car customization
- Texture-based rendering
- Advanced particle effects
- Online leaderboard


## 👨‍💻 Developer

**Masudur Rahman**

GitHub: [Masudur797](https://github.com/Masudur797)

---

⭐ If you find this project interesting, consider giving the repository a star!

Thank you for visiting Highway Racer 3D – Ultimate Edition.
