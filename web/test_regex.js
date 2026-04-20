const text = `  Line:Col  Token Type        Value
  ---- ---  ----------------  -----
  4   :1    KEYWORD           int
  4   :5    IDENTIFIER        main
  4   :9    DELIMITER         (
  4   :10   DELIMITER         )
  4   :12   DELIMITER         {
  5   :5    KEYWORD           int
  5   :9    IDENTIFIER        a
  5   :11   OPERATOR          =
  5   :13   INT_LITERAL       10
  5   :15   DELIMITER         ;
`;

const lines = text.trim().split('\n');
let html = '<table class="token-table"><tr><th>Line:Col</th><th>Token Type</th><th>Value</th></tr>';
let count = 0;

lines.forEach(line => {
    if (line.includes('----') || line.includes('Line:Col')) return;
    
    const match = line.match(/^\s*(\d+\s*:\d+)\s+([A-Z_]+)\s+(.*)$/);
    
    if (match) {
        const loc = match[1].replace(/\s+/g, '');
        const type = match[2];
        let val = match[3].trim();
        count++;
        console.log(`Matched: ${loc} | ${type} | ${val}`);
    } else {
        console.log(`Failed to match line: '${line}'`);
    }
});
console.log('Total tokens matched: ' + count);
