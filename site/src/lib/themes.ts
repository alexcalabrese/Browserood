// Colours from design/brilliant/Styles/theme-*.ds.
export interface Theme {
  window: string;
  strong: string;
  secondary: string;
  accent: string;
  selected: string;
  divider: string;
  overlay: string;
}

export const browserood: Theme = {
  window: "#211D30", strong: "#FFFFFF", secondary: "#ADA7C2", accent: "#3A3356",
  selected: "#FFFFFF", divider: "#2E2942", overlay: "#FFFFFF",
};

export const browseroodLight: Theme = {
  window: "#FFFFFF", strong: "#15121F", secondary: "#5F5A72", accent: "#E4DFF5",
  selected: "#15121F", divider: "#DCD8EA", overlay: "#15121F",
};

export const showcase: { name: string; theme: Theme }[] = [
  { name: "Solarized, light", theme: {
    window: "#FDF6E3", strong: "#073642", secondary: "#52676E", accent: "#DDD6C1",
    selected: "#073642", divider: "#B8B19C", overlay: "#073642" } },
  { name: "Blood, dark", theme: {
    window: "#161616", strong: "#FFFFFF", secondary: "#A2A2A2", accent: "#A8172D",
    selected: "#FFFFFF", divider: "#262626", overlay: "#FFFFFF" } },
  { name: "Catppuccin, light", theme: {
    window: "#EFF1F5", strong: "#4C4F69", secondary: "#5C5F77", accent: "#CCD0DA",
    selected: "#4C4F69", divider: "#ACB0BE", overlay: "#4C4F69" } },
  { name: "Dracula, dark", theme: {
    window: "#282A36", strong: "#F8F8F2", secondary: "#BFC4D9", accent: "#44475A",
    selected: "#F8F8F2", divider: "#191A21", overlay: "#F8F8F2" } },
  { name: "Gruvbox, light", theme: {
    window: "#F2E5BC", strong: "#282828", secondary: "#665C54", accent: "#D5C4A1",
    selected: "#282828", divider: "#A89984", overlay: "#3C3836" } },
];
