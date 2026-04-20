const text = `  2   :1    KEYWORD           int\r
  2   :5    IDENTIFIER        main\r
  2   :9    DELIMITER         (\r
  10  :1    DELIMITER         }`;

const lines = text.trim().split('\n');
lines.forEach(line => {
    const match = line.match(/^\s*(\d+\s*:\d+)\s+([A-Z_]+)\s+(.*)$/);
    console.log(`Matching [${line}]: ${match !== null}`);
});
