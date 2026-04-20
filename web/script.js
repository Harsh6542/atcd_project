/* ============================================================
 *  Mini C Compiler Visualizer — Client Logic
 *  ATCD Project
 * ============================================================ */

/* --- UI State --- */
const elements = {
    editor: document.getElementById('code-editor'),
    lineNumbers: document.getElementById('line-numbers'),
    btnCompile: document.getElementById('btn-compile'),
    sampleDropdown: document.getElementById('sample-menu'),
    statusText: document.getElementById('status-text'),
    statusIndicator: document.getElementById('status-indicator'),
    statusPhase: document.getElementById('status-phase'),
    statusErrors: document.getElementById('status-errors'),
    
    // Output areas
    tokenCount: document.getElementById('token-count'),
    symbolCount: document.getElementById('symbol-count'),
    tacCount: document.getElementById('tac-count'),
    
    tokensOutput: document.getElementById('tokens-output'),
    astOutput: document.getElementById('ast-output'),
    symtabOutput: document.getElementById('symtab-output'),
    tacOutput: document.getElementById('tac-output'),
    
    tokensPlaceholder: document.getElementById('tokens-placeholder'),
    astPlaceholder: document.getElementById('ast-placeholder'),
    symtabPlaceholder: document.getElementById('symtab-placeholder'),
    tacPlaceholder: document.getElementById('tac-placeholder'),
    
    // Pipeline steps
    steps: {
        lex: document.getElementById('step-lex'),
        parse: document.getElementById('step-parse'),
        sem: document.getElementById('step-sem'),
        codegen: document.getElementById('step-codegen')
    }
};

/* --- Editor Logic --- */
elements.editor.addEventListener('input', updateLineNumbers);
elements.editor.addEventListener('scroll', () => {
    elements.lineNumbers.scrollTop = elements.editor.scrollTop;
});

function updateLineNumbers() {
    const lines = elements.editor.value.split('\n').length;
    let numbersHtml = '';
    for (let i = 1; i <= lines; i++) {
        numbersHtml += `${i}<br>`;
    }
    elements.lineNumbers.innerHTML = numbersHtml;
}

// Initial setup
updateLineNumbers();

function clearEditor() {
    elements.editor.value = '';
    updateLineNumbers();
    resetUI();
}

/* --- Tabs Logic --- */
function switchTab(tabId) {
    document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));
    document.querySelectorAll('.tab-content').forEach(t => t.classList.remove('active'));
    
    document.querySelector(`.tab[data-tab="${tabId}"]`).classList.add('active');
    document.getElementById(`tab-${tabId}`).classList.add('active');
}

/* --- Dropdown Logic --- */
function toggleSamples() {
    elements.sampleDropdown.classList.toggle('show');
}

document.addEventListener('click', (e) => {
    if (!e.target.closest('.sample-dropdown')) {
        elements.sampleDropdown.classList.remove('show');
    }
});

/* --- Samples --- */
const samples = {
    basic: `/* Basic Variables & Arithmetic */
int main() {
    int a = 10;
    int b = 20;
    int c;
    float x = 3.14;

    c = (a + b) * (a - b);
    return c;
}`,
    control: `/* Control Flow */
int main() {
    int n = 10;
    int sum = 0;
    int i;

    /* For loop */
    for (i = 1; i <= n; i = i + 1) {
        if (i % 2 == 0) {
            sum = sum + i;
        }
    }
    return sum;
}`,
    functions: `/* Functions & Recursion */
int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

int main() {
    int result = factorial(5);
    return result;
}`,
    arrays: `/* Arrays & Pointers */
int main() {
    int arr[5];
    int *p;
    int i;
    
    for (i = 0; i < 5; i = i + 1) {
        arr[i] = i * 2;
    }
    
    p = &arr[0];
    *p = 100;
    
    return 0;
}`,
    switch: `/* Switch Case */
int main() {
    int day = 3;
    
    switch (day) {
        case 1: printf("Monday"); break;
        case 2: printf("Tuesday"); break;
        case 3: printf("Wednesday"); break;
        default: printf("Other"); break;
    }
    return 0;
}`,
    struct: `/* Structs */
struct Point {
    int x;
    int y;
};

int main() {
    struct Point pt;
    pt.x = 10;
    pt.y = 20;
    return pt.x + pt.y;
}`,
    errors: `/* Demonstrating Semantic Errors */
int main() {
    int x = 10;
    int x; /* ERROR: duplicate decl */
    
    y = 20; /* ERROR: undeclared */
    
    break; /* ERROR: break outside loop */
    
    return 0;
}`
};

function loadSample(key) {
    if (samples[key]) {
        elements.editor.value = samples[key];
        updateLineNumbers();
        elements.sampleDropdown.classList.remove('show');
    }
}

// Load default
loadSample('basic');

/* --- Compiler Interaction --- */

function resetUI() {
    // Reset placeholders
    elements.tokensPlaceholder.style.display = 'flex';
    elements.astPlaceholder.style.display = 'flex';
    elements.symtabPlaceholder.style.display = 'flex';
    elements.tacPlaceholder.style.display = 'flex';
    
    elements.tokensOutput.classList.remove('show');
    elements.astOutput.classList.remove('show');
    elements.symtabOutput.classList.remove('show');
    elements.tacOutput.classList.remove('show');
    
    // Clear outputs
    elements.tokensOutput.innerHTML = '';
    elements.astOutput.innerHTML = '';
    elements.symtabOutput.innerHTML = '';
    elements.tacOutput.innerHTML = '';
    
    // Reset badges
    elements.tokenCount.classList.remove('show');
    elements.symbolCount.classList.remove('show');
    elements.tacCount.classList.remove('show');
    
    // Reset pipeline
    Object.values(elements.steps).forEach(s => {
        s.className = 'pipeline-step';
    });
    
    // Reset status
    elements.statusText.textContent = 'Ready';
    elements.statusIndicator.className = 'status-indicator';
    elements.statusPhase.textContent = '';
    elements.statusErrors.textContent = '';
}

async function compile() {
    const code = elements.editor.value;
    if (!code.trim()) return;

    resetUI();
    
    elements.btnCompile.classList.add('compiling');
    elements.btnCompile.innerHTML = '<span class="btn-icon">⚙️</span> Compiling...';
    elements.statusText.textContent = 'Compiling...';
    elements.statusIndicator.className = 'status-indicator running';

    try {
        // We will call our Node.js local API server
        const response = await fetch('/api/compile', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ code })
        });
        
        const data = await response.json();
        
        if (data.success) {
            processCompilerOutput(data.output);
        } else {
            handleCompilerError(data.error || 'Server error');
        }
        
    } catch (err) {
        handleCompilerError('Failed to connect to compiler server. Ensure server.js is running.');
        console.error(err);
    } finally {
        elements.btnCompile.classList.remove('compiling');
        elements.btnCompile.innerHTML = '<span class="btn-icon">▶</span> Compile';
    }
}

function handleCompilerError(msg) {
    elements.statusText.textContent = 'Compilation Failed';
    elements.statusIndicator.className = 'status-indicator error';
    elements.statusErrors.innerHTML = `<span class="error-msg">${msg}</span>`;
    
    Object.values(elements.steps).forEach(s => s.classList.add('error'));
    
    elements.tokensPlaceholder.style.display = 'none';
    elements.tokensOutput.classList.add('show');
    elements.tokensOutput.innerHTML = `<div class="error-msg">${msg}</div>`;
}

/* --- Parse Compiler Output --- */
function processCompilerOutput(out) {
    // 1. Extract Sections
    const tokensMatch = out.match(/========== PHASE 1: LEXICAL ANALYSIS ==========\s+([\s\S]*?)========== PHASE 2/);
    const astMatch = out.match(/========== ABSTRACT SYNTAX TREE ==========\s+([\s\S]*?)========== SEMANTIC ANALYSIS/);
    const semMatch = out.match(/========== SEMANTIC ANALYSIS ==========\s+([\s\S]*?)========== SYMBOL TABLE/);
    const symMatch = out.match(/========== SYMBOL TABLE ==========\s+([\s\S]*?)(?:========== THREE-ADDRESS CODE|========== COMPILATION SUMMARY)/);
    const tacMatch = out.match(/========== THREE-ADDRESS CODE ==========\s+([\s\S]*?)========== COMPILATION SUMMARY/);
    const summaryMatch = out.match(/========== COMPILATION SUMMARY ==========\s+([\s\S]*?)$/);
    
    // Check overall status
    const isSuccess = out.includes("SUCCESSFUL");
    const semErrors = (out.match(/Semantic Error/g) || []).length;
    const syntaxError = out.includes("Syntax Error") || out.includes("Parsing FAILED");
    
    // Update Pipeline UI
    updatePipeline(syntaxError, semErrors);
    
    // Status Bar
    elements.statusIndicator.className = `status-indicator ${isSuccess ? 'success' : 'error'}`;
    elements.statusText.textContent = isSuccess ? 'Compilation Successful' : 'Compilation Failed';
    
    if (semErrors > 0 || syntaxError) {
        elements.statusErrors.innerHTML = `<span style="color:var(--error)">${syntaxError ? 'Syntax Error' : semErrors + ' Semantic Error(s)'}</span>`;
    } else {
        elements.statusErrors.innerHTML = '<span style="color:var(--success)">0 Errors</span>';
    }

    // Render Data
    if (tokensMatch) renderTokens(tokensMatch[1]);
    if (astMatch && !syntaxError) renderAST(astMatch[1]);
    if (symMatch) renderSymtab(symMatch[1]);
    if (tacMatch) renderTAC(tacMatch[1]);
    
    // If errors exist, show them in AST tab
    if (syntaxError || semErrors > 0) {
        let errStr = '';
        const lines = out.split('\n');
        for (let l of lines) {
            if (l.includes('Error')) {
                errStr += `<div class="error-msg">${l.trim()}</div>`;
            }
        }
        if (errStr) {
            // Prepend errors to AST or Symtab
            if (!syntaxError) {
                elements.astOutput.innerHTML = errStr + elements.astOutput.innerHTML;
            } else {
                elements.astPlaceholder.style.display = 'none';
                elements.astOutput.classList.add('show');
                elements.astOutput.innerHTML = errStr;
            }
        }
    }
}

function updatePipeline(syntaxError, semErrors) {
    // Lex always runs
    elements.steps.lex.classList.add('done');
    
    if (syntaxError) {
        elements.steps.parse.classList.add('error');
        return;
    } else {
        elements.steps.parse.classList.add('done');
    }
    
    if (semErrors > 0) {
        elements.steps.sem.classList.add('error');
        return;
    } else {
        elements.steps.sem.classList.add('done');
    }
    
    elements.steps.codegen.classList.add('done');
}

/* --- Render Tokens --- */
function renderTokens(text) {
    const lines = text.trim().split('\n');
    let html = '<table class="token-table"><tr><th>Line:Col</th><th>Token Type</th><th>Value</th></tr>';
    let count = 0;
    
    lines.forEach(rawLine => {
        const line = rawLine.replace(/\r$/, '');
        if (line.includes('----') || line.includes('Line:Col')) return;
        
        const match = line.match(/^\s*(\d+\s*:\d+)\s+([A-Z_]+)\s+(.*)$/);
        
        if (match) {
            const loc = match[1].replace(/\s+/g, '');
            const type = match[2];
            let val = match[3].trim();
            
            // Map types to colors
            let typeClass = 'keyword';
            if (type === 'IDENTIFIER') typeClass = 'identifier';
            else if (type.includes('LITERAL')) typeClass = 'literal';
            else if (type === 'OPERATOR') typeClass = 'operator';
            else if (type === 'DELIMITER') typeClass = 'delimiter';
            
            // Escape HTML in value
            val = val.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
            
            html += `<tr>
                <td>${loc}</td>
                <td><span class="token-type ${typeClass}">${type}</span></td>
                <td>${val}</td>
            </tr>`;
            count++;
        }
    });
    
    html += '</table>';
    
    elements.tokensPlaceholder.style.display = 'none';
    elements.tokensOutput.classList.add('show');
    elements.tokensOutput.innerHTML = html;
    
    elements.tokenCount.textContent = count;
    elements.tokenCount.classList.add('show');
}

/* --- Render AST --- */
function renderAST(text) {
    let html = '<div class="ast-tree">';
    const lines = text.trim().split('\n');
    
    lines.forEach(line => {
        if (!line.trim()) return;
        
        // Count prefix "|   " for indentation
        const prefixMatch = line.match(/^([| ]*)/);
        const prefix = prefixMatch ? prefixMatch[1] : '';
        const rawContent = line.substring(prefix.length);
        
        // Parse node parts: NODE_TYPE : value (extra)
        let typedVal = rawContent;
        let pClass = "ast-type";
        let parts = rawContent.split(' : ');
        
        let typeStr = parts[0];
        let valStr = parts.length > 1 ? parts[1] : '';
        
        let extraStr = '';
        if (valStr.includes(' (line')) {
            let p2 = valStr.split(' (line');
            valStr = p2[0];
            extraStr = '(line' + p2[1];
        } else if (typeStr.includes(' (line')) {
            let p2 = typeStr.split(' (line');
            typeStr = p2[0];
            extraStr = '(line' + p2[1];
        }
        
        // Escape
        valStr = valStr.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
        
        html += `<div class="ast-node">
            <span class="ast-indent">${prefix.replace(/ /g, '&nbsp;')}</span>
            <span class="ast-type">${typeStr}</span>
            ${valStr ? `<span class="ast-value">: ${valStr}</span>` : ''}
            <span class="ast-extra">${extraStr}</span>
        </div>`;
    });
    
    html += '</div>';
    
    elements.astPlaceholder.style.display = 'none';
    elements.astOutput.classList.add('show');
    elements.astOutput.innerHTML = html;
}

/* --- Render Symbol Table --- */
function renderSymtab(text) {
    const lines = text.trim().split('\n');
    let html = '<table class="symtab-table"><tr><th>Scope</th><th>Name</th><th>Type</th><th>Kind</th><th>Line</th><th>Extra</th></tr>';
    let count = 0;
    
    lines.forEach(line => {
        if (line.includes('|') && !line.includes('+--')) {
            const parts = line.split('|').map(s => s.trim());
            if (parts.length >= 7 && parts[1] !== 'Scope 0') { // Skip header row if matches text
                if (parts[1] === 'Name') return; // actual header
                
                let kindClass = 'variable';
                const kind = parts[4].toLowerCase();
                if (kind.includes('func')) kindClass = 'function';
                else if (kind.includes('param')) kindClass = 'parameter';
                else if (kind.includes('array')) kindClass = 'array';
                else if (kind.includes('struct')) kindClass = 'struct';
                
                html += `<tr>
                    <td>${parts[1]}</td>
                    <td><strong>${parts[2]}</strong></td>
                    <td style="color:#fbbf24">${parts[3]}</td>
                    <td><span class="sym-kind ${kindClass}">${parts[4]}</span></td>
                    <td>${parts[5]}</td>
                    <td style="color:var(--text-muted)">${parts[6]}</td>
                </tr>`;
                count++;
            }
        }
    });
    
    html += '</table>';
    
    if (count > 0) {
        elements.symtabPlaceholder.style.display = 'none';
        elements.symtabOutput.classList.add('show');
        elements.symtabOutput.innerHTML = html;
        
        elements.symbolCount.textContent = count;
        elements.symbolCount.classList.add('show');
    }
}

/* --- Render TAC --- */
function renderTAC(text) {
    const lines = text.trim().split('\n');
    let html = '<div class="tac-output">';
    let count = 0;
    
    lines.forEach(line => {
        if (!line.trim() || line.includes('Total instr')) return;
        
        let cLine = line;
        
        // Formatting
        if (line.includes('function ')) {
            html += `<div class="tac-func">${line.trim()}</div>`;
            return;
        }
        
        const numMatch = line.match(/^\s*(\d+):(.*)/);
        if (numMatch) {
            count++;
            const num = numMatch[1];
            let instr = numMatch[2].trim();
            
            // Colorize TAC
            instr = instr.replace(/\b(ifFalse|goto|param|call|return|print)\b/g, '<span class="tac-keyword">$1</span>');
            instr = instr.replace(/\b(L\d+)\b/g, '<span class="tac-label">$1</span>');
            instr = instr.replace(/ (\+|-|\*|\/|==|!=|<|>|<=|>=|&&|\|\|) /g, ' <span class="tac-op">$1</span> ');
            
            html += `<div class="tac-line">
                <span class="tac-num">${num}:</span>
                <span class="tac-instr">${instr}</span>
            </div>`;
        } else {
            // Label or other
            html += `<div class="tac-line"><span class="tac-instr" style="margin-left: 52px; color: #818cf8;">${line.trim()}</span></div>`;
        }
    });
    
    html += '</div>';
    
    elements.tacPlaceholder.style.display = 'none';
    elements.tacOutput.classList.add('show');
    elements.tacOutput.innerHTML = html;
    
    elements.tacCount.textContent = count;
    elements.tacCount.classList.add('show');
}
