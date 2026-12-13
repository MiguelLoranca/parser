@ // stray character
` // stray character
    "hello            // unterminated string
'a                // unterminated char
'' // empty char constant
    "\x" // \x with no hex digits
    1.2.3 // too many dots
    09 // 9 isn't an octal digit
    0x // hex prefix with no digits
    1e+ // exponent with no digits
    123abc // bad suffix on a number
    1.5U // U isn't allowed on a float
/* never closed   // unterminated comment (keep this last)
