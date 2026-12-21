/**
 * Loads the game data every screen needs once the game folder is known.
 */
import { parseTextEng } from "../assets/textEng.js";
import { parseMessagesEng } from "../assets/messagesEng.js";
import { SpriteCache } from "../assets/spriteCache.js";
import { MusicPlayer } from "../assets/media.js";
import { AmbientSound } from "../ui/ambientSound.js";

/** Placeholder in texts that the game replaces by the family name. */
const PLAYER_NAME_TOKEN = "[player_name]";

/** Text lookup bound to the loaded Pharaoh_Text.eng. */
export class Texts {
  #table;

  constructor(table) {
    this.#table = table;
  }

  /** Returns text `group:index`, trimmed; `playerName` fills the [player_name] token. */
  get(group, index, { playerName = "" } = {}) {
    return this.#table.get(group, index).replace(PLAYER_NAME_TOKEN, playerName).trim();
  }

  /** Returns text `group:index` as stored, with the spaces that the native text width counts at its ends. */
  getUntrimmed(group, index) {
    return this.#table.get(group, index);
  }

  /** Returns all strings of a group. */
  group(group) {
    return this.#table.group(group);
  }
}

/** Reads texts, messages and prepares sprite and music access; stores them on `context`. */
export async function loadGameData(context, gameFolder) {
  const [textBytes, messageBytes] = await Promise.all([
    gameFolder.readBytes("Pharaoh_Text.eng"),
    gameFolder.readBytes("Pharaoh_MM.eng"),
  ]);
  context.texts = new Texts(parseTextEng(textBytes));
  context.messages = parseMessagesEng(messageBytes);
  context.sprites = new SpriteCache(gameFolder);
  context.music?.stop();
  context.music = new MusicPlayer(gameFolder);
  context.ambient?.stop();
  context.ambient = new AmbientSound(gameFolder);
}
