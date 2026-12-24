# Docs

Note: As noted in the README file, all of this was reverse-engineered by one guy
in his basement.

## Savestring format

The savestring format consists of encoded blocks, separated by semicolons. An
encoded block consists of the encoded name, encoded position, encoded rotation,
encoded color, and encoded material.

```text
encoded-name encoded-position [encoded-rotation [encoded-color] [encoded-material]]
```

(Square brackets mean that something is optional in the format.)

This forms the basic encoding format for blocks. There is more stuff that can
be included in blocks, but we'll get to that later.

By the way, I call these separator semicolons "block terminators" and you can
see this term being used in the source code.

### Encoded names

Encoded names are literally the encoded form of a block name. You can find a big
list of all the encoded names in the `block_name_db.txt` file. Here's a sample
line from the file:

```text
X(Block, "Block", "G", 43, offset3(), F)
```

`"Block"` is the full name of the block, and `G` is the encoded name. `43` is
the block ID, which is a numerical representation of block names.

Unfortunately, one character isn't enough to encode all blocks so Tomtom
extended the encoded name format with the special characters `#` and `%`. When
the savestring decoder finds one of these characters, it treats the following
character as being part of the encoded name.

The `Erreur` block has a block ID of `Error` in-game, however it is `0` in the
code. This was done because a) it makes sense, and b) representing all block IDs
as strings just for `Erreur` is a waste.

There are some blocks that are not listed in the build tool but can be placed
using other methods, like `Erreur` and the block names beginning with `_Legacy`.
However there are some unlisted blocks that can't be placed at all. These are
restricted blocks.

In the past you could see every block, restricted or not, in the block search
menu if you left the search box empty. Now that's not possible but the block
limiter search menu shows (some) restricted blocks, so I'm also aware of these
unlisted blocks:

- Loki Spawner
- Junction Block
- Physics Block
- Connector Block
- Block Painter
- Shared EEPROM
- Checkered Block

There're probably more though. Also, I don't know what the encoded names of
these restricted blocks are, because well, you can't place them.

Restricted blocks have the name `e_unknown_XXX_` in `bl::block_name`, where
`XXX` is their block ID. The reason why names like `eLoki_Spawner` or
`eJunction_Block` are not used is that I don't know which restricted block
corresponds to which block ID. Technically the enumerator values don't strictly
have to correspond to block IDs, but I wanted to be consistent.

Some blocks, specifically beams (`Beam 1x2`, `Beam 1x3`, etc.) have control
characters (`\x02`, `\x03`, etc.) as their encoded names. This unfortunately
means that you cannot encode/decode these blocks on some systems.

### Encoded positions and colors

Encoded positions are just numbers encoded according to a character set. The
character set is:

```text
ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789#$
```

Thus `0` is `A` and `63` is `$`. This is called the *BL64* character set (by
me). It's basically Base64 but with `#$` instead of `+/`. This means that the
BL64 charset can encode a 6-bit number.

Positions are composed of 3 numbers, each of which can be from 0 to 255; a 8-bit
number. To create an encoded position, all you have to do is bit-pack these 3
8-bit numbers like this:

```text
MSB|zzzzzzzzyyyyyyyyxxxxxxxx|LSB
```

Then simply encode each 6-bit chunk according to BL64, just like what you'd do
in Base64 encoding:

```text
MSB|zzzzzz zzyyyy yyyyxx xxxxxx|LSB
```

The first character in the encoded position is `xxxxxx`. The second character is
`yyyyxx`, and so on.

Colors are encoded in the same way.

### Encoded rotations

Encoded rotations are just numbers encoded according to the BL64 charset.

Rotations are composed of 3 numbers, each of which can be `0`, `1`, `2`, or `3`;
a 2-bit number. To create an encoded rotation, all you have to do is bit-pack
these 3 2-bit numbers like this and then encode it according to the charset:

```text
MSB|zzyyxx|LSB
```

### Encoded materials

Encoded materials are really simple. They're just characters with a 1:1
correspondence to decoded materials, which you can see in `material_db.txt`.

### Values

Well that's the basics, but there's more. Notably, we need to understand how
values are encoded. Values, are, well, values for blocks. They contain encoded
info for things like configurations of blocks or cake slice combinations or
buzzer pitches or dip switch values, etc. For things like levers and toggle
buttons, values are not used and instead a more boolean mechanism is used:
activated(-ness). We'll get to that later. For now though, we're interested in
values.

Values extend upon the basic encoding format shown earlier and begin with a `/`
(slash):

```text
basic-encoding ["/" value]
```

(Text contained in double quotes represent literal text.)

`=`s (equal signs) and `^` (carets) have to be "escaped" using `/`, so to speak,
in the value if the block is not a component. Components, by the way, are blocks
that have at least one connector on them, meaning that they can be wired. By
"escape", I mean that a `/` has to appear before any `=` or `^` that might
appear in the value. Note that `>` characters are not escaped. `/`s themselves
aren't escaped either.

When values are put into savestrings, semicolons are automatically converted to
Greek question marks. This is because semicolons have a special meaning (block
terminator) so something else has to be used instead. Conversely, Greek question
marks are converted to normal semicolons during savestring parsing. Field-style
value encoding formats (see the "Value format" section) also perform this
Greek<->normal conversion. Notably, signs and text buttons do not perform this
conversion so it is done at savestring encode/decode time instead.

### World IDs and activated-ness

All component blocks have something called a world ID that is unique to that
particular block. It is used for identifying/referencing blocks in wire
connections.

World IDs are encoded using a positional number system. It is not base-10
though. It is base-71. The bl library provides the `bl::encode_bl71()` and
`bl::decode_bl71()` functions for encoding and decoding these base-71 digits.

The character set for these base-71 digits is called "BL71" which stands for
"Build Logic (character set) 71", for lack of a better name. Note that the name
"BL71" is not official; I coined it myself. You'll see this BL*xx* pattern being
used in the rest of the docs and in the source code.

World IDs come after `value` (or `basic-encoding` if `value` is not present) and
begin with the `=` character, like so:

```text
1$BwfA=1
```

The `=1` part is the world ID.

But now let's get to activated-ness. As mentioned earlier, some blocks like
levers and toggle buttons do not use values to represent their on/off state.
Instead they use activated-ness, which is a boolean mechanism designed
specifically for this purpose. How is it encoded? Well, to signal that a block
is activated, the `=` (equal sign) that starts a world ID is replaced with a `>`
(right angle bracket). `>` behaves the same as `=` except it indicates the block
is activated.

### Wires

Time for the fun part. Wires.

A block can have incoming wires (that is, wires that start at some other block
and go to this block). The first incoming wire starts with a `^` or `>` and then
consists of a destination connector, destination world ID, source connector, and
source world ID in the following format:

```text
dst-con dst-world-id "_" src-con src-world-id
```

This wire data comes after `value` or `basic-encoding` like world IDs. Wire data
and world IDs cannot both be specified, but this is fine, because wire data is a
superset of world IDs. This is because "incoming wires" *means* that its
destination is the current block, meaning that the "destination world ID"
mentioned previously in the first incoming wire is just the world ID of the
current block, making it equivalent to the world ID you'd find after `=`.

Each of the rest of the incoming wires are in this format:

```text
"." dst-con src-world-id src-con
```

However there is a special case for when the source world ID is equal to the
destination world ID. In this "to-self" case, the first incoming wire is encoded
like this:

```text
dst-con dst-world-id "-" src-con
```

And for the rest of the incoming wires:

```text
"*" dst-con src-con
```

`=`s can only introduce world IDs, and `^`s can only introduce wires. However,
`>`s can introduce either one.

## Value format

You thought it was over? Not yet, buddy. Values are their own little world too.

Each block has its own unique way of encoding their values, but there are a few
common patterns.

Notably for blocks that have configurations, like your kill modules or player
detectors or speakers, the value consists of any number of *fields* (unofficial
term). Each field has the following format:

```text
len-min-one contents
```

`len-min-one` is a number encoded in the *BL82* character set (again, unofficial
term). It represents the length of `contents` minus 1. Therefore, an encoded
`len-min-one` of `0` signals that `contents` is 1 character long.

For the case where `contents` has zero length, a `` ` `` is used in place of
`len-min-one`.

Here's a funny quirk: in the BL82 character set, the exclaimation mark appears
*twice*. That's right. Both 62 and 78 are encoded to `!`. But which number is
picked when decoding a `!`? The answer is 78. This means that if you have a 63
character long string, Build Logic will treat it as a 79 character long string
therefore causing the game to read data further than the string and into the
rest of the value. The game does not read further than the end of the value
though, so no game-breaking exploits unfortunately.

Another quirk: in block configurations that have a field in which you can type
arbitrary text like HTTP transmitters, you can type `/=` or `/^` and the game
will treat each of them as being 2 characters long. But when the game loads the
block, it will remove the `/`s in the `/=`s and `/^`s because it thinks that
it's a value escape. Therefore you have a buggy configuration where the field
length is longer than the actual field content. Just like the previous quirk,
this causes the game to read data further than the field and into the rest of
the value. But again, unfortunately, the game does not go further than the end
of the value.

Anyways, it's over. Right? No. There's still a special case where `len-min-one`
is too big to fit in the BL82 character set. What to do then? Well, this
alternative format is used for fields:

```text
"|" len "~" contents
```

Where `len` represents the length of `contents`. `len` is encoded in the same
format as world IDs. I personally call the `len` part surrounded by `|` and `~`
the *extended field length*.

### Other formats

Of course, not all blocks use the field-style format for their values.
Generally, blocks that do not have configurations use their own unique format.
Here's a list of them:

- `Delay`s:
  The format for delay blocks is trivial: a single character representing the
  encoded delay interval.
- `Timer`s:
  Basically the same as delay blocks.
- `Dip Switches`'s:
  This is also trivial: the block value is equal to the hexadecimal value of the
  switches.
- `EEPROM`s:
  EEPROMs are more interesting. Their values consist of address-value pairs,
  like this:

  ```text
  address value
  ```

  `address` and `value` are encoded like world IDs and are zero-padded. Notably,
  the addresses and values are stored in the reverse bit order; for example an
  address like `0101` is actually represented as `1010` in the block value.
- `Block Placer`s:
  Block placers remember the type and the rotation of the last block they
  placed. This memory is stored in the value, of which the following format is
  utilized:

  ```text
  block-id encoded-rotation
  ```

  `block-id` and `encoded-rotation` are what you think they are. For `Erreur`
  blocks, `block-id` is equal to `Error`.
- `16 Bit EEPROM`s:
  Basically the same as regular 8-bit EEPROMs except the zero-pad width is
  different (2 for 8-bit EEPROMs, 3 for 16-bit EEPROMs).
- `Teleport Module A`s and `Teleport Module B`s:
  The usual field-style value format is used. However, the teleport offset is
  represented as one field, whose `contents` look like this:

  ```text
  x " " y " " z
  ```

  Where `x`, `y`, and `z` are the teleport offset components (converted into
  strings).
- `Buzzer`s:
  Trivial: a single character is used to represent the encoded pitch.
- `Cake`s:
  Combinations of cake slices are represented by a 8-bit integer. The value of a
  cake is the world ID encoding of the integer.
- `Kill Module`s:
  The fields representing 3D values, such as the detection size, have the
  following format:

  ```text
  x "," y "," z
  ```

  `x`, `y`, and `z` have the following format:

  ```text
  ["-"] integer-part ["\x02" fractional-part]
  ```

  `integer-part` and `fractional-part` are base-75 encoded numbers (using, you
  guessed it, the *BL75* character set). These base-75 numbers are called
  *units* in the code, for lack of a better name.

  When decoded, `integer-part` and `fractional-part` represent the integer and
  fractional parts of a decimal number, respectively. Note that
  `fractional-part` is reversed, so `123.456` would actually have an unencoded
  `fractional-part` of `654`. Tomtom probably did this to handle cases like
  `42.001`, as having a `fractional-part` of `001` would lose information (is it
  `1` or `001`?).

  The optional `-` determines whether the number is positive or negative.

  Just like with beam blocks, the `\x02` control character being used as the
  encoded decimal separator may cause problems on some systems.
- `Player Detector`s:
  The 3D value encoding is the same as in kill modules.
- `Keypad`s:
  Now here comes the fun part. The field for the encoded code digits consists of
  chunks delimited by `:`s (colons). Each chunk is a world ID encoded integer.
  When decoded, it has the following format:

  ```text
  "1" chunk-digits
  ```

  `chunk-digits` are the code digits for the chunk. The unencoded code digits
  for a keypad are simply the concatenation of the `chunk-digits`'s.
