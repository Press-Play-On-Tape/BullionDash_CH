#include "src/utils/CHGameExt.h"

// ----------------------------------------------------------------------------
//  Initialise state ..
//
void splashScreen_Init() {

    gameState = GameState::SplashScreen;

}


// ----------------------------------------------------------------------------
//  Handle state updates .. 
//
void splashScreen() { 

    if (chGame.justPressed(A_BUTTON) || chGame.justPressed(B_BUTTON)) {
        
        gameState = GameState::Intro; 

    }


    Sprites::drawOverwrite(32, CENTRE_Y + 17, PPOT, 0);

    uint8_t y = 17; 
    switch (chGame.frameCount % 48) {

        case 12 ... 23:
            y = 30; 
            /*-fallthrough*/

        case 0 ... 11:
            Sprites::drawOverwrite(91, CENTRE_Y + 25, PPOT_Arrow, 0); 
            break;

        case 24 ... 35:
            y = 31; 
            break;

        default: // 36 ... 47:
            y = 32; 
            break;

    }

    // At y = 17 the dot sits on the tape's border: white in the original art, so
    // it was never seen. It is not drawn there now the border can be coloured.
    if (y != 17) chGame.drawPixel(52, CENTRE_Y + y, WHITE);
    if (y % 2 == 0) {
        Sprites::drawOverwrite(45, CENTRE_Y + 28, PPOT_Spindle, 0);
    }

}
