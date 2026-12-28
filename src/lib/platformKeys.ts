export const windows = typeof navigator !== "undefined" && /Windows/i.test(navigator.userAgent);
export function platformKeys(keys: string) {
  return windows ? keys.replace(/⌘\/Ctrl/g, "Ctrl").replace(/⌘/g, "Ctrl+")
    .replace(/⇧/g, "Shift+").replace(/⌥/g, "Alt+").replace(/↵/g, "Enter") : keys;
}
