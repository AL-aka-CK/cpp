#include <SFML/Graphics.hpp> // SFML library for creating the window, drawing shapes and displaying text.
#include <iostream> // Allows us to print messages to the console.
#include <cmath> // Provides mathematical functions such as abs().
#include <string> // Allows us to use text strings.
#include <algorithm> // Provides functions such as max().
#include <cctype> // Provides functions such as tolower() and toupper().

// WINDOW AND BOARD SETTINGS

// Each chess square is 80 pixels wide and 80 pixels tall.
const int SIZE = 80;

// The chessboard has 8 rows and 8 columns.
// 8 * 80 = 640 pixels for the entire window.
const int WINDOW_SIZE = SIZE * 8;

// CHESSBOARD

// This array stores the current position of every chess piece.
// Each row contains 8 characters, representing the 8 columns.
// Lowercase letters represent black pieces.
// Uppercase letters represent white pieces.
// (r = rook. n = knight. b = bishop. q = queen. k = king. p = pawn. . = empty square.)
// The first row is the top of the board (black side).
// The last row is the bottom of the board (white side).

char board[8][8] = {
    {'r','n','b','q','k','b','n','r'},
    {'p','p','p','p','p','p','p','p'},
    {'.','.','.','.','.','.','.','.'},
    {'.','.','.','.','.','.','.','.'},
    {'.','.','.','.','.','.','.','.'},
    {'.','.','.','.','.','.','.','.'},
    {'P','P','P','P','P','P','P','P'},
    {'R','N','B','Q','K','B','N','R'}
};

// GAME VARIABLES

// Determines whose turn it is.
// true  = white player's turn.
// false = black player's turn.
bool whiteTurn = true;

// These variables store the coordinates of the selected piece.
// -1 means that no piece is currently selected.
int selectedX = -1;
int selectedY = -1;

// Indicates whether the game has ended.
bool gameOver = false;

// Stores the message displayed to the players,
// for example CHECK, CHECKMATE or STALEMATE.
std::string gameMessage = "";

// PAWN PROMOTION VARIABLES

// A pawn reaching the opposite end of the board
// must be promoted before the next player's turn starts.
bool promotionPending = false;

// Stores the position of the pawn waiting for promotion.
int promotionX = -1;
int promotionY = -1;

// BASIC HELPER FUNCTIONS

// Checks whether a chess piece belongs to the white player.
// Uppercase letters are white pieces.
bool isWhite(char p) {
    return p >= 'A' && p <= 'Z';
}

// Checks whether a coordinate is inside the chessboard.
// Valid coordinates are between 0 and 7.
bool inside(int x, int y) {
    return x >= 0 && x < 8 && y >= 0 && y < 8;
}

// Converts a chess piece character into its Unicode symbol.
// These symbols are displayed graphically using the loaded font.
// (AI was used to find unicode for each piece)
sf::Uint32 getPieceUnicode(char p) {
    switch (p) {
        case 'K': return 0x2654;
        case 'Q': return 0x2655;
        case 'R': return 0x2656;
        case 'B': return 0x2657;
        case 'N': return 0x2658;
        case 'P': return 0x2659;

        case 'k': return 0x265A;
        case 'q': return 0x265B;
        case 'r': return 0x265C;
        case 'b': return 0x265D;
        case 'n': return 0x265E;
        case 'p': return 0x265F;
    }
    // Returns 0 if the character is not a recognised piece.
    return 0;
}

// CHECKING WHETHER A PIECE CAN MOVE THROUGH A PATH (AI used for this part)

// This helper function checks whether all squares between two positions are empty.

// It is important for rooks, bishops and queens, because these pieces cannot jump over other pieces.

// x1, y1 = starting position.
// x2, y2 = destination position.
bool pathClear(int x1, int y1, int x2, int y2) {

    // Calculate the direction in which we need to move.
    // dx can be -1(left/up), 0 or 1(right/down).
    // dy can be -1, 0 or 1.
    int dx = (x2 > x1) - (x2 < x1);
    int dy = (y2 > y1) - (y2 < y1);

    // Start checking the square immediately after the starting square.
    int x = x1 + dx;
    int y = y1 + dy;

    // Continue until we reach the destination.
    while (x != x2 || y != y2) {

        // If a square between the two positions is occupied,
        // the piece cannot move along this path.
        if (board[y][x] != '.')
            return false;

        // Move one square further in the calculated direction.
        x += dx;
        y += dy;
    }
    // No pieces were found in the path.
    return true;
}

// BASIC CHESS MOVEMENT RULES

// Checks whether a piece follows its normal movement rules.

// This function checks the movement pattern of each piece.
// It does not yet check whether moving the piece exposes its own king to an attack. That is handled by legalMove().
bool validMove(int x1, int y1, int x2, int y2) {

    // A destination outside the board is never valid.
    if (!inside(x2, y2))
        return false;

    // Get the moving piece and the destination piece.
    char p = board[y1][x1];
    char target = board[y2][x2];

    // An empty square cannot move.
    if (p == '.')
        return false;

    // A player cannot capture their own pieces.
    if (target != '.' && isWhite(p) == isWhite(target))
        return false;

    // In chess, the king is never actually captured.
    // The game ends when the king is checkmated.
    if (target != '.' && std::tolower(target) == 'k')
        return false;

    // Calculate the horizontal and vertical movement.
    int dx = x2 - x1;
    int dy = y2 - y1;

    // Convert the piece character to lowercase so that
    // white and black pieces can use the same movement rules.
    switch (std::tolower(p)) {

        // PAWN MOVEMENT
        case 'p': {

            // White pawns move upwards (-1).
            // Black pawns move downwards (+1).
            int dir = isWhite(p) ? -1 : 1;

            // The starting row of each player's pawns.
            int start = isWhite(p) ? 6 : 1;

            // Pawns move forward one square if it is empty.
            if (dx == 0 && target == '.') {

                if (dy == dir)
                    return true;

                // Pawns can move two squares on their first move,
                // but only if both squares are empty. (AI used for this part)
                if (y1 == start && dy == 2 * dir &&
                    board[y1 + dir][x1] == '.')
                    return true;
            }
            // Pawns capture diagonally, one square forward.
            if (std::abs(dx) == 1 && dy == dir &&
                target != '.')
                return true;
            return false;
        }

        // ROOK MOVEMENT
        // A rook moves horizontally or vertically.
        // It cannot jump over other pieces.
        case 'r':
            return (dx == 0 || dy == 0) &&
                   pathClear(x1, y1, x2, y2);

        // BISHOP MOVEMENT
        // A bishop moves diagonally.
        case 'b':
            return std::abs(dx) == std::abs(dy) &&
                   pathClear(x1, y1, x2, y2);

        // QUEEN MOVEMENT
        // A queen combines rook and bishop movement.
        case 'q':
            return (dx == 0 || dy == 0 ||
                    std::abs(dx) == std::abs(dy)) &&
                   pathClear(x1, y1, x2, y2);

        // KNIGHT MOVEMENT
        // A knight moves in an L shape:
        // two squares in one direction and one in the other.
        // Knights can jump over other pieces.
        case 'n':
            return std::abs(dx) * std::abs(dy) == 2;

        // KING MOVEMENT
        // A king can move one square in any direction.
        case 'k':
            return std::max(std::abs(dx), std::abs(dy)) == 1;
    }
    // If none of the movement rules match, the move is invalid.
    return false;
}

// CHECKING WHETHER A SQUARE IS UNDER ATTACK (AI help was used in parts of this block)

// This function checks whether a particular square is attacked by the specified player.

// It examines every piece belonging to that player and checks whether that piece could attack the target square.

// tx, ty = square being checked.
// byWhite = true if checking attacks from white pieces.
bool squareAttacked(int tx, int ty, bool byWhite) {

    // Go through every square on the chessboard.
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {

            char p = board[y][x];

            // Ignore empty squares and pieces belonging
            // to the other player.
            if (p == '.' || isWhite(p) != byWhite)
                continue;

            // Calculate the distance from this piece
            // to the square being checked.
            int dx = tx - x;
            int dy = ty - y;

            // Check the attack pattern of the current piece.
            switch (std::tolower(p)) {

                case 'p': {
                    // Pawns attack diagonally, not straight ahead.
                    int dir = byWhite ? -1 : 1;

                    if (std::abs(dx) == 1 && dy == dir)
                        return true;

                    break;
                }

                case 'n':
                    // Check whether the square is in knight range.
                    if (std::abs(dx) * std::abs(dy) == 2)
                        return true;
                    break;

                case 'k':
                    // A king attacks all adjacent squares.
                    if (std::max(std::abs(dx), std::abs(dy)) == 1)
                        return true;
                    break;

                case 'r':
                    // A rook attacks along rows and columns.
                    if ((dx == 0 || dy == 0) &&
                        pathClear(x, y, tx, ty))
                        return true;
                    break;

                case 'b':
                    // A bishop attacks diagonally.
                    if (std::abs(dx) == std::abs(dy) &&
                        pathClear(x, y, tx, ty))
                        return true;
                    break;

                case 'q':
                    // A queen attacks diagonally, horizontally
                    // and vertically.
                    if ((dx == 0 || dy == 0 ||
                         std::abs(dx) == std::abs(dy)) &&
                        pathClear(x, y, tx, ty))
                        return true;
                    break;
            }
        }
    }
    // No attacking piece was found.
    return false;
}

// CHECKING WHETHER A KING IS IN CHECK

// This function locates the selected player's king and checks whether the opponent attacks its square.

// white = true checks the white king.
// white = false checks the black king.
bool inCheck(bool white) {

    int kingX = -1;
    int kingY = -1;

    // Choose the correct king character.
    char king = white ? 'K' : 'k';

    // Search the entire board for that king.
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {

            if (board[y][x] == king) {
                kingX = x;
                kingY = y;
            }
        }
    }
    // If the king cannot be found, treat the position as invalid.
    if (kingX == -1)
        return true;

    // Check whether the opponent attacks the king's position.
    return squareAttacked(kingX, kingY, !white);
}

// CHECKING WHETHER A MOVE IS LEGAL (AI help was used in some parts of this block)

// This function checks whether a move is legal,
// including whether it leaves the moving player's king safe.

// It temporarily makes the move, checks the king, and then restores the original board position.

// This prevents players from making moves that expose their king.
// Checks whether a move is legal,
// including whether it leaves the moving player's king safe.
bool legalMove(int x1, int y1, int x2, int y2) {

    // First check the normal movement rules.
    if (!inside(x1, y1) || !inside(x2, y2))
        return false;

    if (!validMove(x1, y1, x2, y2))
        return false;

    // Save the moving and captured pieces.
    char movingPiece = board[y1][x1];
    char capturedPiece = board[y2][x2];

    // Temporarily perform the move on the board.
    board[y2][x2] = movingPiece;
    board[y1][x1] = '.';

    // Check whether the moving player's king is still in check.
    bool stillInCheck = inCheck(isWhite(movingPiece));

    // Restore the original board position.
    board[y1][x1] = movingPiece;
    board[y2][x2] = capturedPiece;

    // A move is legal only if the king is not left in check.
    return !stillInCheck;
}

// CHECKING WHETHER A PLAYER HAS ANY LEGAL MOVES

// This function checks every possible destination
// for every piece belonging to the selected player.

// It is used to determine whether the player can escape check
// or whether the position is stalemate.
bool hasLegalMove(bool white) {

    // Check every square as a possible starting position.
    for (int y1 = 0; y1 < 8; y1++) {
        for (int x1 = 0; x1 < 8; x1++) {

            char p = board[y1][x1];

            // Ignore empty squares and the opponent's pieces.
            if (p == '.' || isWhite(p) != white)
                continue;

            // Try every square as a possible destination.
            for (int y2 = 0; y2 < 8; y2++) {
                for (int x2 = 0; x2 < 8; x2++) {

                    // If at least one legal move exists,
                    // the player is not completely trapped.
                    if (legalMove(x1, y1, x2, y2))
                        return true;
                }
            }
        }
    }
    // No legal move was found.
    return false;
}

// FINISHING A TURN AND CHECKING GAME STATUS

// This function changes the current player and checks whether the new player is in check, checkmate, or stalemate.

// It is called after a normal move or after pawn promotion.
void finishTurn() {

    // Switch to the other player.
    whiteTurn = !whiteTurn;

    // Check whether the new player's king is attacked.
    bool check = inCheck(whiteTurn);

    // Check whether the player has any legal moves.
    bool movesAvailable = hasLegalMove(whiteTurn);

    // If there are no legal moves, the game has ended.
    if (!movesAvailable) {
        gameOver = true;

        // No legal moves while in check means checkmate.
        if (check) {

            gameMessage = whiteTurn
                ? "CHECKMATE! Black wins!"
                : "CHECKMATE! White wins!";
        }
        else {

            // No legal moves without being in check means stalemate.
            gameMessage = "STALEMATE! The game is a draw!";
        }
    }
    else if (check) {

        // The player is in check but still has legal moves.
        gameMessage = whiteTurn
            ? "White is in CHECK!"
            : "Black is in CHECK!";
    }
    else {
        // No special game condition.
        gameMessage = "";
    }
    // Clear the currently selected piece.
    selectedX = -1;
    selectedY = -1;
}

// DRAWING THE CHESSBOARD AND PIECES (AI help used to display the pop-up window and transform pieces into theyre unicode symbols)

// This function draws the complete chessboard,
// including squares, pieces, possible moves and messages.

// window = SFML window where everything is drawn.
// font = font used to display the chess pieces and messages.
void drawBoard(sf::RenderWindow& window, sf::Font& font) {

    // Go through all 64 board squares.
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {

            // Create a square with the correct dimensions.
            sf::RectangleShape square(
                sf::Vector2f(SIZE, SIZE)
            );

            // Set the position of the square in the window.
            square.setPosition(
                static_cast<float>(x * SIZE),
                static_cast<float>(y * SIZE)
            );

            // Alternate between light and dark square colours.
            bool light = (x + y) % 2 == 0;

            square.setFillColor(
                light ? sf::Color(240, 217, 181)
                      : sf::Color(181, 136, 99)
            );

            // Change the selected square to yellow.
            if (x == selectedX && y == selectedY)
                square.setFillColor(sf::Color(230, 190, 50));

            // Draw the square.
            window.draw(square);

            // Read the piece stored in this board position.
            char p = board[y][x];

            // Only draw a piece if the square is not empty.
            if (p != '.') {

                sf::Text piece;

                // Set the font used for the chess symbol.
                piece.setFont(font);

                // Convert the piece character into its Unicode symbol.
                piece.setString(sf::String(getPieceUnicode(p)));

                // Set the size of the chess piece.
                piece.setCharacterSize(65);

                // White pieces are white; black pieces are black.
                piece.setFillColor(
                    isWhite(p) ? sf::Color::White : sf::Color::Black
                );

                // Position the piece inside its square.
                piece.setPosition(
                    static_cast<float>(x * SIZE + 7),
                    static_cast<float>(y * SIZE - 2)
                );

                // Draw the piece on the window.
                window.draw(piece);
            }
        }
    }

// SHOWING POSSIBLE MOVES

    // If a piece is selected, display green dots on all squares where it can legally move.
    if (selectedX != -1) {

        for (int y = 0; y < 8; y++) {
            for (int x = 0; x < 8; x++) {

                // Check whether this destination is legal.
                if (legalMove(selectedX, selectedY, x, y)) {

                    // Create a small green circle.
                    sf::CircleShape dot(8);

                    dot.setFillColor(
                        sf::Color(30, 100, 30, 180)
                    );

                    // Centre the circle inside the destination square.
                    dot.setPosition(
                        static_cast<float>(x * SIZE + SIZE / 2 - 8),
                        static_cast<float>(y * SIZE + SIZE / 2 - 8)
                    );

                    // Draw the possible-move marker.
                    window.draw(dot);
                }
            }
        }
    }

    // PAWN PROMOTION INSTRUCTIONS (AI help used to display the pop-up window)

    // Display a panel when a pawn reaches the opposite side.
    if (promotionPending) {

        // Create a dark background panel.
        sf::RectangleShape panel(sf::Vector2f(560, 100));
        panel.setFillColor(sf::Color(40, 40, 40, 240));
        panel.setPosition(40, 270);
        window.draw(panel);

        // Display the promotion instruction.
        sf::Text prompt;
        prompt.setFont(font);
        prompt.setCharacterSize(22);
        prompt.setFillColor(sf::Color::White);
        prompt.setString(
            "Promote pawn: press Q, R, B or N"
        );
        prompt.setPosition(65, 285);
        window.draw(prompt);

        // Display the available promotion choices.
        sf::Text choices;
        choices.setFont(font);
        choices.setCharacterSize(18);
        choices.setFillColor(sf::Color::White);
        choices.setString(
            "Q = Queen  R = Rook  B = Bishop  N = Knight"
        );
        choices.setPosition(65, 325);
        window.draw(choices);
    }

    // DISPLAY CHECK, CHECKMATE OR STALEMATE MESSAGE

    // Display the current game message if one exists.
    if (!gameMessage.empty()) {

        sf::Text message;
        message.setFont(font);
        message.setCharacterSize(24);
        message.setFillColor(sf::Color::Red);
        message.setString(gameMessage);
        message.setPosition(10, 5);

        window.draw(message);
    }

    // Display a larger panel when the game has ended.
    if (gameOver) {

        sf::RectangleShape panel(sf::Vector2f(560, 90));
        panel.setFillColor(sf::Color(30, 30, 30, 230));
        panel.setPosition(40, 270);
        window.draw(panel);

        sf::Text result;
        result.setFont(font);
        result.setCharacterSize(25);
        result.setFillColor(sf::Color::White);
        result.setString(gameMessage);
        result.setPosition(60, 300);

        window.draw(result);
    }
}

// MAIN PROGRAM

int main() {

    // Create the chess window.
    // The window is 640 x 640 pixels.
    //(AI help used here)
    sf::RenderWindow window(
        sf::VideoMode(WINDOW_SIZE, WINDOW_SIZE),
        "Two Player Chess"
    );

    // Limit the game to 10 frames per second as more is not needed.
    window.setFramerateLimit(10);

    // LOAD THE FONT

    sf::Font font;

    // Load the Windows font containing chess symbols.
    if (!font.loadFromFile("C:/Windows/Fonts/seguisym.ttf")) {

        // Display an error if the font cannot be loaded.
        std::cout << "Could not load font!\n";

        return 1;
    }

    // MAIN GAME LOOP

    // The game continues running while the window is open.
    while (window.isOpen()) {

        sf::Event event;

        // Process all events waiting in the event queue.
        // Events include mouse clicks, keyboard presses and closing.
        while (window.pollEvent(event)) {

            // Close the game window when the user clicks X.
            if (event.type == sf::Event::Closed)
                window.close();

            // Do not accept any more moves after the game ends.
            if (gameOver)
                continue;

            // HANDLE PAWN PROMOTION

            // If a pawn is waiting for promotion,
            // listen for a keyboard key instead of mouse movement.
            if (promotionPending &&
                event.type == sf::Event::KeyPressed) {

                char choice = '\0';

                // Q selects a queen.
                if (event.key.code == sf::Keyboard::Q)
                    choice = 'q';

                // R selects a rook.
                if (event.key.code == sf::Keyboard::R)
                    choice = 'r';

                // B selects a bishop.
                if (event.key.code == sf::Keyboard::B)
                    choice = 'b';

                // N selects a knight.
                if (event.key.code == sf::Keyboard::N)
                    choice = 'n';

                // Only continue if the user pressed a valid key.
                // (AI help used for this block)
                if (choice != '\0') {

                    // Convert the chosen piece into uppercase
                    // if the pawn belongs to the white player.
                    if (whiteTurn)
                        choice = static_cast<char>(std::toupper(choice));

                    // Replace the pawn with the chosen piece.
                    board[promotionY][promotionX] = choice;

                    // Promotion is complete.
                    promotionPending = false;

                    // Finish the player's turn and check the game status.
                    finishTurn();
                }
                // Do not process normal mouse moves while the promotion choice is still pending.
                continue;
            }

            // HANDLE MOUSE CLICKS
            
            // Only process left mouse button clicks. (AI help used here)
            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {

                // Convert mouse pixel coordinates into board coordinates.

                // For example, pixel position 160, 240 corresponds
                // to board column 2 and row 3.
                int x = event.mouseButton.x / SIZE;
                int y = event.mouseButton.y / SIZE;

                // Ignore clicks outside the chessboard.
                if (!inside(x, y))
                    continue;

                // SELECTING A PIECE

                // If no piece is selected, try selecting one.
                if (selectedX == -1) {

                    char p = board[y][x];

                    // A player can only select their own pieces.
                    if (p != '.' && isWhite(p) == whiteTurn) {
                        selectedX = x;
                        selectedY = y;
                    }
                }

                // MOVING A SELECTED PIECE
                
                else {
                    // Clicking the selected piece again cancels the selection.
                    if (x == selectedX && y == selectedY) {

                        selectedX = -1;
                        selectedY = -1;
                    }
                    // Otherwise, check whether the move is legal.
                    else if (legalMove(
                        selectedX, selectedY, x, y)) {

                        // Save the moving piece.
                        char p = board[selectedY][selectedX];

                        // Move the piece to its destination.
                        board[y][x] = p;

                        // Empty the original square.
                        board[selectedY][selectedX] = '.';

                        // Clear the selection.
                        selectedX = -1;
                        selectedY = -1;

                        // CHECK FOR PAWN PROMOTION
                        
                        // If a white pawn reaches the top row, ask the white player to promote it.
                        if (p == 'P' && y == 0) {

                            promotionPending = true;
                            promotionX = x;
                            promotionY = y;
                        }
                        // If a black pawn reaches the bottom row, ask the black player to promote it.
                        else if (p == 'p' && y == 7) {

                            promotionPending = true;
                            promotionX = x;
                            promotionY = y;
                        }
                        // If no promotion is needed,
                        // finish the turn immediately.
                        else {
                            finishTurn();
                        }
                    }

                    // SELECTING ANOTHER PIECE
                    
                    else {
                        char p = board[y][x];

                        // If the clicked square contains another piece belonging to the current player, select that piece instead.
                        if (p != '.' && isWhite(p) == whiteTurn) {

                            selectedX = x;
                            selectedY = y;
                        }
                        else {
                            // Otherwise cancel the selection.
                            selectedX = -1;
                            selectedY = -1;
                        }
                    }
                }
            }
        }
        // DRAWING AND DISPLAYING THE FRAME
        
        // Clear the previous frame.
        window.clear();

        // Draw the current chessboard and all its contents.
        drawBoard(window, font);

        // Display the completed frame on the screen.
        window.display();
    }
    // The program ends after the window closes.
    return 0;
}