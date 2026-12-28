import js from "@eslint/js";
import { defineConfig, globalIgnores } from "eslint/config";
import * as plain from "eslint-parser-plain";
import astro from "eslint-plugin-astro";
import prettier from "eslint-plugin-prettier/recommended";
import globals from "globals";
import tseslint from "typescript-eslint";

export default defineConfig(
  globalIgnores([".astro/**", "dist/**", "Debug/**"]),
  prettier,
  {
    files: ["**/*.{js,mjs,ts,astro}"],
    extends: [js.configs.recommended],
    rules: {
      curly: "error",
      eqeqeq: "error",
      "no-var": "error",
      "prefer-const": "error",
      "prefer-template": "error",
      "no-useless-concat": "error",
    },
  },
  {
    files: ["*.mjs"],
    languageOptions: { globals: globals.node },
  },
  {
    files: ["src/**/*.{js,ts}"],
    languageOptions: { globals: globals.browser },
  },
  {
    files: ["**/*.{ts,astro}"],
    extends: [tseslint.configs.recommended],
    rules: {
      "@typescript-eslint/consistent-type-imports": "error",
      "@typescript-eslint/no-unused-vars": ["error", { argsIgnorePattern: "^_" }],
    },
  },
  {
    files: ["src/**/*.scss"],
    languageOptions: { parser: plain },
  },
  ...astro.configs.recommended
);
