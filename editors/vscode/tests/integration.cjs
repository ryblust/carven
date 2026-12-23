const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const fsSync = require('node:fs');
const path = require('node:path');
const vscode = require('vscode');

function diagnosticsWhen(uri, predicate) {
    return new Promise((resolve, reject) => {
        const timer = setTimeout(() => {
            listener.dispose();
            reject(
                new Error(
                    'Timed out waiting for diagnostics: ' +
                        JSON.stringify(vscode.languages.getDiagnostics(uri)),
                ),
            );
        }, 15000);
        const check = () => {
            const values = vscode.languages.getDiagnostics(uri);
            if (!predicate(values)) return;
            clearTimeout(timer);
            listener.dispose();
            resolve(values);
        };
        const listener = vscode.languages.onDidChangeDiagnostics(({ uris }) => {
            if (uris.some((changed) => changed.toString() === uri.toString())) check();
        });
        check();
    });
}

function wordAt(text, line, token) {
    const begin = text.indexOf(token);
    assert.notEqual(begin, -1, token);
    return new vscode.Range(line, begin, line, begin + token.length);
}

function closedDocument(document) {
    return new Promise((resolve, reject) => {
        const timer = setTimeout(() => {
            listener.dispose();
            reject(new Error('VS Code did not close ' + document.uri.toString()));
        }, 5000);
        const listener = vscode.workspace.onDidCloseTextDocument((closed) => {
            if (closed.uri.toString() !== document.uri.toString()) return;
            clearTimeout(timer);
            listener.dispose();
            resolve();
        });
    });
}

async function checkImportPaths(workspace) {
    const uri = vscode.Uri.joinPath(workspace, 'navigation/view.cv');
    const document = await vscode.workspace.openTextDocument(uri);
    await vscode.window.showTextDocument(document);
    async function locations(line, token) {
        const point = wordAt(document.lineAt(line).text, line, token).start;
        const found = await vscode.commands.executeCommand(
            'vscode.executeDefinitionProvider', uri, point,
        );
        return (found ?? []).map((item) => ({
            uri: item.targetUri ?? item.uri,
            range: item.targetSelectionRange ?? item.range,
        }));
    }
    async function file(line, token, name) {
        const targets = await locations(line, token);
        assert.equal(targets.length, 1, JSON.stringify(targets));
        assert.equal(targets[0].uri.toString(), vscode.Uri.joinPath(workspace, name).toString());
        assert(targets[0].range.isEqual(new vscode.Range(0, 0, 0, 0)));
    }
    await file(0, 'token', 'navigation/token.cv');
    const standard = await locations(1, 'utf');
    assert.equal(standard.length, 1);
    assert.match(standard[0].uri.path, /\/crafts\/carven\/std\/utf\.cv$/);
    assert.notEqual(standard[0].uri.toString(),
        vscode.Uri.joinPath(workspace, 'crafts/carven/std/utf.cv').toString());
    await fs.access(standard[0].uri.fsPath);
    await file(2, 'quoted.hpp', 'navigation/quoted.hpp');
    await file(3, 'absolute.hpp', 'navigation/header-7ujvvzv1/中文/absolute.hpp');
    const system = await locations(4, 'string_view');
    if (process.platform === 'darwin' || system.length) {
        assert.equal(system.length, 1, JSON.stringify(system));
        if (process.platform === 'darwin') {
            assert.match(system[0].uri.path, /\/c\+\+\/v1\/string_view$/);
        } else {
            assert.match(system[0].uri.path, /\/string_view$/);
        }
        await fs.access(system[0].uri.fsPath);
    }
    const local = vscode.Uri.joinPath(workspace, 'navigation/native/string_view');
    await fs.writeFile(local.fsPath, '#error navigation only needs a path\n');
    await file(4, 'string_view', 'navigation/native/string_view');
    await fs.unlink(local.fsPath);
    const restored = await locations(4, 'string_view');
    assert.deepEqual(restored.map(item => item.uri.toString()), system.map(item => item.uri.toString()));
    if (system.length) assert(restored[0].range.isEqual(system[0].range));
    await file(8, 'selected.hpp', 'navigation/native/selected.hpp');
    const shadow = vscode.Uri.joinPath(workspace, 'selected.hpp');
    await fs.writeFile(shadow.fsPath, '#error earlier search result\n');
    await file(8, 'selected.hpp', 'selected.hpp');
    await fs.unlink(shadow.fsPath);
    await file(8, 'selected.hpp', 'navigation/native/selected.hpp');
    assert.deepEqual(await locations(5, 'missing.hpp'), []);
    assert.deepEqual(await locations(6, 'path comment'), []);
    assert.equal((await locations(7, 'utf'))[0].uri.toString(), standard[0].uri.toString());
    const missing = vscode.Uri.joinPath(workspace, 'navigation/missing.hpp');
    await fs.writeFile(missing.fsPath, '#pragma once\n');
    await file(5, 'missing.hpp', 'navigation/missing.hpp');
    await fs.unlink(missing.fsPath);
    assert.deepEqual(await locations(5, 'missing.hpp'), []);
    const edit = new vscode.WorkspaceEdit();
    edit.replace(uri, wordAt(document.lineAt(0).text, 0, '.token'), '.other');
    assert(await vscode.workspace.applyEdit(edit));
    assert(document.isDirty);
    assert.match(await fs.readFile(uri.fsPath, 'utf8'), /^import \.token /);
    await file(0, 'other', 'navigation/other.cv');
}

async function checkReferenceRanges(document, position, expected) {
    const result = await vscode.commands.executeCommand(
        'vscode.executeReferenceProvider', document.uri, position,
    );
    assert.equal(result.length, expected.length, JSON.stringify(result));
    for (const range of expected) {
        assert(result.some((item) => item.uri.toString() === document.uri.toString() &&
            item.range.isEqual(range)), JSON.stringify({ range, result }));
    }
}

async function checkProjectReferences(workspace, document, provide) {
    const helper = vscode.Uri.joinPath(workspace, 'helper.cv');
    const caller = vscode.Uri.joinPath(workspace, 'reference_caller.cv');
    const callerDisk = await fs.readFile(caller.fsPath, 'utf8');
    const dependencyDisk = await fs.readFile(helper.fsPath, 'utf8');
    const callerLines = callerDisk.split('\n');
    const mainImport = wordAt(document.lineAt(0).text, 0, 'provide');
    const callerImport = wordAt(callerLines[0], 0, 'provide');
    const callerUse = wordAt(callerLines[2], 2, 'provide');

    async function expectLocations(origin, range, declaration, includesCall) {
        const expected = [
            new vscode.Location(document.uri, mainImport),
            new vscode.Location(document.uri, provide),
            new vscode.Location(helper, declaration),
            new vscode.Location(caller, callerImport),
        ];
        if (includesCall) expected.push(new vscode.Location(caller, callerUse));
        const found = await vscode.commands.executeCommand(
            'vscode.executeReferenceProvider', origin, range.start,
        );
        assert(Array.isArray(found), JSON.stringify(found));
        assert.equal(found.length, expected.length, JSON.stringify(found));
        for (const target of expected) {
            assert(found.some((item) => item.uri.toString() === target.uri.toString() &&
                item.range.isEqual(target.range)), JSON.stringify({ target, found }));
        }
    }
    assert(!vscode.workspace.textDocuments.some((item) => item.uri.toString() === caller.toString()));
    await expectLocations(document.uri, provide, wordAt(dependencyDisk, 0, 'provide'), true);

    const dependency = await vscode.workspace.openTextDocument(helper);
    const dependent = await vscode.workspace.openTextDocument(caller);
    const edit = new vscode.WorkspaceEdit();
    edit.insert(helper, new vscode.Position(0, 0), '// unsaved dependency\n');
    edit.replace(caller, wordAt(callerLines[2], 2, 'provide()'), '8usize');
    assert(await vscode.workspace.applyEdit(edit));
    assert(dependency.isDirty && dependent.isDirty);
    const shifted = wordAt(dependency.lineAt(1).text, 1, 'provide');
    await expectLocations(document.uri, provide, shifted, false);
    assert.equal(await fs.readFile(helper.fsPath, 'utf8'), dependencyDisk);
    assert.equal(await fs.readFile(caller.fsPath, 'utf8'), callerDisk);

    const field = wordAt(dependent.lineAt(6).text, 6, 'item');
    const other = wordAt(dependent.lineAt(7).text, 7, 'item');
    const uses = [...dependent.lineAt(8).text.matchAll(/item/g)].map(({ index }) =>
        new vscode.Range(8, index, 8, index + 4));
    const shadow = wordAt(dependent.lineAt(9).text, 9, 'item');
    await checkReferenceRanges(dependent, uses[0].start, [field, ...uses]);
    const rebind = new vscode.WorkspaceEdit();
    // Equal-width replacement keeps these ranges valid across the edit.
    rebind.replace(caller, wordAt(dependent.lineAt(8).text, 8, 'Record'), 'Other ');
    assert(await vscode.workspace.applyEdit(rebind));
    await checkReferenceRanges(dependent, uses[1].start, [other, ...uses, shadow]);
    await checkReferenceRanges(dependent, field.start, [field]);
}

async function checkScannerReferences() {
    const path = process.env.CARVEN_EDITOR_TEST_SCAN;
    assert(path);
    const document = await vscode.workspace.openTextDocument(vscode.Uri.file(path));
    await vscode.window.showTextDocument(document);
    const text = document.getText();
    const start = text.indexOf('let check_scanners');
    assert(start >= 0);
    const end = text.indexOf('    for size in 0usize..66', start);
    assert(end > start);
    const closure = text.slice(start, end);
    const facts = {};
    for (const [name, count] of [['bytes', 3], ['actual', 6]]) {
        const ranges = [...closure.matchAll(new RegExp(`\\b${name}\\b`, 'g'))].map(({ index }) =>
            new vscode.Range(document.positionAt(start + index),
                document.positionAt(start + index + name.length)),
        );
        assert.equal(ranges.length, count, name);
        const query = name === 'bytes' ? ranges[0] : ranges.at(-1);
        await checkReferenceRanges(document, query.start, ranges);
        facts[name] = ranges;
    }
    assert.equal(document.getText(), await fs.readFile(path, 'utf8'));
    return facts;
}

async function checkLocalReferences(workspace) {
    const uri = vscode.Uri.joinPath(workspace, 'references.cv');
    const document = await vscode.workspace.openTextDocument(uri);
    await vscode.window.showTextDocument(document);
    const disk = await fs.readFile(uri.fsPath, 'utf8');
    const selected = (line) => wordAt(document.lineAt(line).text, line, 'actual');
    async function expectReferences(queryLine, expectedLines) {
        return checkReferenceRanges(document, selected(queryLine).start, expectedLines.map(selected));
    }

    await expectReferences(3, [1, 2, 3, 7, 10]);
    await expectReferences(5, [4, 5]);
    await expectReferences(16, [15, 16]);
    const edit = new vscode.WorkspaceEdit();
    edit.insert(uri, new vscode.Position(10, 0), '        let actual = 4;\n');
    assert(await vscode.workspace.applyEdit(edit));
    assert(document.isDirty);
    await expectReferences(1, [1, 2, 3, 7]);
    await expectReferences(11, [10, 11]);
    assert.equal(await fs.readFile(uri.fsPath, 'utf8'), disk);
}

async function checkConstantHover(workspace) {
    const uri = vscode.Uri.joinPath(workspace, 'constants.cv');
    const document = await vscode.workspace.openTextDocument(uri);
    const editor = await vscode.window.showTextDocument(document);
    const declaration = wordAt(document.lineAt(1).text, 1, 'options');
    const reference = wordAt(document.lineAt(4).text, 4, 'options');
    const field = wordAt(document.lineAt(3).text, 3, 'options');
    async function hover(range, ...includes) {
        const results = await vscode.commands.executeCommand('vscode.executeHoverProvider', uri, range.start);
        assert(results.some((entry) => entry.range.isEqual(range) &&
            entry.contents.some((part) => includes.every((text) => part.value?.includes(text)))),
        JSON.stringify({ range, includes, results }));
    }
    await hover(declaration, 'Type: `[str; 2]`', 'Value:', '["😀", "test"]');
    await hover(reference, 'Type: `[str; 2]`', 'Value:', '["😀", "test"]');
    await hover(field, 'Field declaration', 'options: u16');
    const definitions = await vscode.commands.executeCommand('vscode.executeDefinitionProvider', uri, field.start);
    const definition = definitions.find((location) => location.uri?.toString() === uri.toString());
    assert(definition?.range.isEqual(wordAt(document.lineAt(0).text, 0, 'options')), JSON.stringify(definitions));
    assert(await editor.edit((edit) => edit.replace(document.lineAt(1).range, 'private const options = ["edited"];')));
    await hover(reference, 'Type: `[str; 1]`', 'Value:', '["edited"]');
    await vscode.commands.executeCommand('workbench.action.files.revert');
    await hover(reference, 'Type: `[str; 2]`', 'Value:', '["😀", "test"]');
}

async function checkUnfinishedCall(workspace) {
    const uri = vscode.Uri.joinPath(workspace, 'unfinished.cv');
    const doc = await vscode.workspace.openTextDocument(uri);
    const editor = await vscode.window.showTextDocument(doc);
    const original = doc.getText();
    const source = (suffix) => original.replace('width: u32', 'width: u16').replace('.name);', '.' + suffix);
    const replace = async (text) => {
        const end = doc.lineAt(doc.lineCount - 1).range.end;
        assert(await editor.edit((builder) => builder.replace(new vscode.Range(new vscode.Position(0, 0), end), text)));
    };
    const history = [];
    const inspect = async (type) => {
        const range = wordAt(doc.lineAt(4).text, 4, 'width');
        const hovers = await vscode.commands.executeCommand('vscode.executeHoverProvider', uri, range.start);
        assert(hovers.some(h => h.range?.isEqual(range) && h.contents.some(t => t.value?.includes(type))), JSON.stringify(hovers));
        history.push({ version: doc.version, type });
    };
    await inspect('u32');
    for (const suffix of [')', '']) {
        await replace(source(suffix));
        const at = wordAt(doc.lineAt(5).text, 5, 'active_case(e).').end;
        const list = await vscode.commands.executeCommand('vscode.executeCompletionItemProvider', uri, at, '.');
        const labels = list.items.map(x => x.label.label ?? x.label);
        const item = list.items[labels.indexOf('name')];
        assert(item, JSON.stringify(labels));
        const range = item.range?.replacing ?? item.range ?? item.textEdit?.range;
        assert(range?.isEmpty && range.start.isEqual(at), JSON.stringify(item));
        const text = item.textEdit?.newText ?? item.insertText ?? 'name';
        assert.equal(text, 'name');
        assert(await editor.edit(b => b.replace(range, text)));
        assert.equal(doc.getText(), source('name' + suffix));
        history.push({ version: doc.version, suffix, labels });
        assert(await editor.edit(b => b.insert(doc.lineAt(5).range.end, suffix ? ';' : ');')));
        await inspect('u16');
        await vscode.commands.executeCommand('workbench.action.files.revert');
        assert.equal(doc.getText(), original);
        await inspect('u32');
    }
    return history;
}

async function checkNativeDeclaration(workspace) {
    const uri = vscode.Uri.joinPath(workspace, 'constants.cv');
    const document = await vscode.workspace.openTextDocument(uri);
    const editor = await vscode.window.showTextDocument(document);
    const disk = document.getText();
    const draft = 'private ex fn score() -> i32 => 42;';
    assert(await editor.edit((edit) => edit.insert(new vscode.Position(0, 0), draft + '\n')));
    const prefix = wordAt(draft, 0, 'ex');
    const list = await vscode.commands.executeCommand('vscode.executeCompletionItemProvider', uri, prefix.end);
    const item = list.items.find(({ label }) => (label.label ?? label) === 'export(cpp) fn');
    assert(item, JSON.stringify(list.items));
    const range = item.range?.replacing ?? item.range ?? item.textEdit?.range;
    assert(range?.isEqual(prefix));
    const replacement = item.textEdit?.newText ?? item.insertText;
    assert.equal(replacement, 'export(cpp)');
    assert(await editor.edit((edit) => edit.replace(range, replacement)));
    const declaration = document.lineAt(0).text;
    assert.equal(declaration, 'private export(cpp) fn score() -> i32 => 42;');
    const hovers = await vscode.commands.executeCommand(
        'vscode.executeHoverProvider', uri, wordAt(declaration, 0, 'score').start,
    );
    const contents = hovers.flatMap((entry) => entry.contents.map((part) => part.value));
    assert(contents.some((text) => text?.includes('private export(cpp) fn score()')), JSON.stringify(contents));
    await vscode.commands.executeCommand('workbench.action.files.revert');
    assert.equal(document.getText(), disk);
}

async function checkEnumCompletion(workspace) {
    const uri = vscode.Uri.joinPath(workspace, 'enum_completion.cv');
    const dependency = vscode.Uri.joinPath(workspace, 'enum_members.cv');
    const document = await vscode.workspace.openTextDocument(uri);
    await vscode.window.showTextDocument(document);
    const replacement = wordAt(document.lineAt(2).text, 2, 'AlTAIL');
    const empty = wordAt(document.lineAt(3).text, 3, 'Foo2::').end;

    async function members(at, range, expected, trigger) {
        const list = await vscode.commands.executeCommand(
            'vscode.executeCompletionItemProvider', uri, at, trigger,
        );
        const items = list.items.filter((item) => item.kind === vscode.CompletionItemKind.EnumMember);
        assert.deepEqual(items.map((item) => [item.label.label ?? item.label, item.detail]), expected);
        for (const item of items) {
            const actual = item.range?.replacing ?? item.range ?? item.textEdit?.range;
            assert(actual?.isEqual(range), JSON.stringify({ actual, range }));
            assert.equal(item.insertText ?? item.textEdit?.newText, item.label.label ?? item.label);
        }
    }

    await members(empty, new vscode.Range(empty, empty), [['Alpha', 'Alpha(i32)'], ['Beta', 'Beta(String)']], ':');
    const prefix = replacement.start.translate(0, 2);
    await members(prefix, replacement, [['Alpha', 'Alpha(i32)']]);

    const slot = wordAt(document.lineAt(4).text, 4, 'a: 1, ').end;
    async function fields(at, range, expected) {
        const list = await vscode.commands.executeCommand('vscode.executeCompletionItemProvider', uri, at);
        const items = list.items;
        assert.deepEqual(items.map((item) => [item.label.label ?? item.label, item.detail]), expected);
        for (const item of items) {
            assert.equal(item.kind, vscode.CompletionItemKind.Field);
            const actual = item.range?.replacing ?? item.range ?? item.textEdit?.range;
            assert(actual?.isEqual(range), JSON.stringify({ actual, range }));
            assert.equal(item.insertText ?? item.textEdit?.newText, (item.label.label ?? item.label) + ': ');
        }
        return items;
    }
    await fields(slot, new vscode.Range(slot, slot), [['beta', 'beta: i32'], ['gamma', 'gamma: i32']]);
    const fieldRange = wordAt(document.lineAt(5).text, 5, 'betTAIL');
    const [item] = await fields(fieldRange.start.translate(0, 3), fieldRange, [['beta', 'beta: i32']]);
    const rhs = wordAt(document.lineAt(6).text, 6, 'beta: betaLocal').start.translate(0, 8);
    const values = await vscode.commands.executeCommand('vscode.executeCompletionItemProvider', uri, rhs);
    assert(values.items.some((value) => (value.label.label ?? value.label) === 'betaLocal'));
    assert(!values.items.some((value) => value.kind === vscode.CompletionItemKind.Field));

    const original = await vscode.workspace.openTextDocument(dependency);
    async function dot(at, range, kind, expected) {
        const start = performance.now();
        const list = await vscode.commands.executeCommand('vscode.executeCompletionItemProvider', uri, at, '.');
        const elapsedMs = performance.now() - start;
        assert.deepEqual(list.items.map((item) => [item.label.label ?? item.label, item.detail]), expected);
        for (const item of list.items) {
            assert.equal(item.kind, kind);
            assert((item.range?.replacing ?? item.range ?? item.textEdit?.range)?.isEqual(range));
            assert.equal(item.insertText ?? item.textEdit?.newText, item.label.label ?? item.label);
        }
        return { items: list.items, elapsedMs };
    }
    async function dotDefinition(line, use, declarationLine) {
        const name = wordAt(document.lineAt(line).text, line, '.' + use).start.translate(0, 1);
        const targets = await vscode.commands.executeCommand('vscode.executeDefinitionProvider', uri, name);
        assert(targets.some((entry) =>
            (entry.targetUri ?? entry.uri).toString() === dependency.toString() &&
            (entry.targetSelectionRange ?? entry.range).isEqual(wordAt(original.lineAt(declarationLine).text, declarationLine, use))),
        JSON.stringify(targets));
    }
    const dotField = wordAt(document.lineAt(7).text, 7, 'beTAIL');
    const receiver = await dot(dotField.start.translate(0, 2), dotField, vscode.CompletionItemKind.Field, [['beta', 'beta: i32']]);
    const contextAt = wordAt(document.lineAt(8).text, 8, '= .').end;
    const contextRange = new vscode.Range(contextAt, contextAt);
    const contextual = await dot(contextAt, contextRange, vscode.CompletionItemKind.EnumMember, [['Alpha', 'Alpha(i32)'], ['Beta', 'Beta(String)']]);
    const acceptedDots = new vscode.WorkspaceEdit();
    acceptedDots.replace(uri, dotField, receiver.items[0].insertText);
    acceptedDots.replace(uri, contextRange, contextual.items[0].insertText + '(2)');
    assert(await vscode.workspace.applyEdit(acceptedDots));
    await dotDefinition(7, 'beta', 1);
    await dotDefinition(8, 'Alpha', 0);
    const revertDots = new vscode.WorkspaceEdit();
    revertDots.replace(uri, wordAt(document.lineAt(7).text, 7, '.beta'), '.beTAIL');
    revertDots.replace(uri, wordAt(document.lineAt(8).text, 8, '.Alpha(2)'), '.');
    assert(await vscode.workspace.applyEdit(revertDots));

    const accept = new vscode.WorkspaceEdit();
    accept.replace(uri, fieldRange, (item.insertText ?? item.textEdit?.newText) + '2');
    assert(await vscode.workspace.applyEdit(accept));
    const at = wordAt(document.lineAt(5).text, 5, 'beta').start;
    const definitions = await vscode.commands.executeCommand('vscode.executeDefinitionProvider', uri, at);
    assert(definitions.some((definition) =>
        (definition.targetUri ?? definition.uri).toString() === dependency.toString() &&
        (definition.targetSelectionRange ?? definition.range).isEqual(wordAt(original.lineAt(1).text, 1, 'beta'))),
    JSON.stringify(definitions));

    const edit = new vscode.WorkspaceEdit();
    edit.replace(dependency, wordAt(original.lineAt(0).text, 0, 'Alpha(i32)'), 'Alpine(u16)');
    edit.replace(dependency, wordAt(original.lineAt(1).text, 1, 'beta: i32'), 'better: u16');
    assert(await vscode.workspace.applyEdit(edit));
    assert(original.isDirty);
    assert.match(await fs.readFile(dependency.fsPath, 'utf8'), /Alpha\(i32\)/);
    await members(prefix, replacement, [['Alpine', 'Alpine(u16)']]);
    await fields(slot, new vscode.Range(slot, slot), [['better', 'better: u16'], ['gamma', 'gamma: i32']]);
    await dot(dotField.start.translate(0, 2), dotField, vscode.CompletionItemKind.Field, [['better', 'better: u16']]);
    await dot(contextAt, contextRange, vscode.CompletionItemKind.EnumMember, [['Alpine', 'Alpine(u16)'], ['Beta', 'Beta(String)']]);
    return { receiverFirstMs: receiver.elapsedMs, contextualFirstMs: contextual.elapsedMs };
}

async function checkCraftSource(workspace) {
    const core = vscode.Uri.joinPath(workspace, 'crafts/carven/std/core.cv');
    const file = vscode.Uri.joinPath(workspace, 'crafts/carven/std/utf.cv');
    const dependency = await vscode.workspace.openTextDocument(core);
    const source = await vscode.workspace.openTextDocument(file);
    await vscode.window.showTextDocument(source);
    const missing = wordAt(source.lineAt(0).text, 0, 'workspace_value');
    await diagnosticsWhen(file, (values) => values.some((d) =>
        d.range.isEqual(missing) && d.message.includes('not declared by its target module'),
    ));
    const edit = new vscode.WorkspaceEdit();
    edit.insert(core, dependency.lineAt(dependency.lineCount - 1).range.end,
        'export fn workspace_value() -> usize => 42;\n');
    assert(await vscode.workspace.applyEdit(edit));
    assert(dependency.isDirty);
    await diagnosticsWhen(file, (values) => values.length === 0);
    const call = wordAt(source.lineAt(1).text, 1, 'workspace_value');
    const defs = await vscode.commands.executeCommand('vscode.executeDefinitionProvider', file, call.start);
    assert(defs.some((d) => (d.targetUri ?? d.uri).toString() === core.toString() &&
        (d.targetSelectionRange ?? d.range).start.line === 1));
    const hovers = await vscode.commands.executeCommand('vscode.executeHoverProvider', file, call.start);
    assert(hovers.some((h) => h.contents.some((c) => c.value?.includes('workspace_value'))));
}

async function checkInstanceMethods(workspace) {
    const uri = vscode.Uri.joinPath(workspace, 'operations.cv');
    const imported = vscode.Uri.joinPath(workspace, 'operation_dependency.cv');
    const source = await vscode.workspace.openTextDocument(uri);
    await vscode.window.showTextDocument(source);
    const dep = await vscode.workspace.openTextDocument(imported);

    async function methods(line, word, expected) {
        const range = wordAt(source.lineAt(line).text, line, 'sample.' + word);
        const from = range.start.translate(0, 'sample.'.length);
        const at = from.translate(0, word === '' ? 0 : 1);
        const replacement = new vscode.Range(from, range.end);
        const result = await vscode.commands.executeCommand('vscode.executeCompletionItemProvider', uri, at, '.');
        const items = result.items.filter((item) => item.kind !== vscode.CompletionItemKind.Text);
        assert.deepEqual(items.map((item) => [
            item.label.label ?? item.label, item.detail, item.insertText ?? item.textEdit?.newText,
        ]), expected);
        for (const item of items) {
            assert.equal(item.kind, vscode.CompletionItemKind.Method);
            assert((item.range?.replacing ?? item.range ?? item.textEdit?.range)?.isEqual(replacement));
        }
        return replacement;
    }

    const tick = ['tick', 'const fn tick(self) -> i32', 'tick()'];
    const range = await methods(1, 'tTAIL', [tick]);
    await methods(2, '', [tick]);
    await methods(3, 'tTAIL', [['tick', tick[1], 'tick']]);
    await methods(4, '', []);
    await methods(5, 't', [['tick', 'const fn tick(self) -> u16', 'tick()']]);
    await methods(6, 't', [tick, ['touch', 'fn touch(&self)', 'touch()']]);

    const edited = new vscode.WorkspaceEdit();
    edited.replace(uri, range, tick[2]);
    assert(await vscode.workspace.applyEdit(edited));
    assert.match(source.lineAt(1).text, /sample\.tick\(\);/);
    const definitions = await vscode.commands.executeCommand(
        'vscode.executeDefinitionProvider', uri, wordAt(source.lineAt(1).text, 1, 'tick').start,
    );
    assert(definitions.some((item) =>
        (item.targetUri ?? item.uri).toString() === imported.toString()
        && (item.targetSelectionRange ?? item.range).isEqual(wordAt(dep.lineAt(2).text, 2, 'tick'))),
    JSON.stringify(definitions));

    const changed = new vscode.WorkspaceEdit();
    changed.replace(imported, wordAt(dep.lineAt(2).text, 2, 'tick'), 'tock');
    assert(await vscode.workspace.applyEdit(changed));
    assert(dep.isDirty);
    assert.match(await fs.readFile(imported.fsPath, 'utf8'), /fn tick\(self\)/);
    await methods(3, 'tTAIL', [['tock', 'const fn tock(self) -> i32', 'tock']]);
}

async function textMate(extension) {
    // Use the same grammar engine bundled with this copy of VS Code.
    function vscodeDependency(name) {
        for (const directory of ['node_modules.asar', 'node_modules']) {
            const entry = path.join(vscode.env.appRoot, directory, name);
            if (fsSync.existsSync(entry)) return entry;
        }
        throw new Error(`VS Code module unavailable: ${name}`);
    }

    const textmate = require(vscodeDependency('vscode-textmate'));
    const onigRoot = vscodeDependency('vscode-oniguruma');
    const onig = require(onigRoot);
    await onig.loadWASM(await fs.readFile(path.join(onigRoot, 'release/onig.wasm')));
    const grammarPath = path.join(extension.extensionPath, 'syntaxes/carven.tmLanguage.json');
    const grammar = textmate.parseRawGrammar(await fs.readFile(grammarPath, 'utf8'), grammarPath);
    const registry = new textmate.Registry({
        onigLib: Promise.resolve({
            createOnigScanner: (patterns) => new onig.OnigScanner(patterns),
            createOnigString: (text) => new onig.OnigString(text),
        }),
        loadGrammar: async (scope) => (scope === 'source.carven' ? grammar : null),
    });
    try {
        const tokens = await registry.loadGrammar('source.carven');
        assert(tokens);
        const cases = [
            ['let empty = values.is_empty();', 'is_empty', 'entity.name.function.carven'],
            ['let empty = values.is_empty();', 'values', 'variable.other.carven'],
            ['let width = point.width;', 'width;', 'variable.other.carven'],
            ['let char = point.Vector;', 'char', 'variable.other.carven'],
            ['let char = point.Vector;', 'Vector', 'variable.other.carven'],
            [
                'let result = starts_with(text, prefix);',
                'starts_with',
                'entity.name.function.carven',
            ],
            ['let result = other<usize>(text);', 'other', 'entity.name.function.carven'],
            ['let value = left < right > (42);', 'left', 'variable.other.carven'],
            ['if (valid) {}', 'if', 'keyword.control.carven'],
            ['fn provide() {}', 'provide', 'entity.name.function.carven'],
            ['// is_empty()', 'is_empty', 'comment.line.double-slash.carven'],
            ['let label = "starts_with()";', 'starts_with', 'string.quoted.double.carven'],
        ];
        return cases.map(([input, word, expected]) => {
            const index = input.indexOf(word);
            const token = tokens
                .tokenizeLine(input)
                .tokens.find((token) => token.startIndex <= index && index < token.endIndex);
            assert(token, input);
            assert.equal(token.scopes.at(-1), expected, input);
            return { input, word, scopes: token.scopes };
        });
    } finally {
        registry.dispose();
    }
}

async function testExtension() {
    const extension = vscode.extensions.getExtension('carven-lang.carven-vscode');
    assert(extension);
    assert.equal(extension.packageJSON.version, process.env.CARVEN_EDITOR_TEST_VERSION);
    assert.match(extension.extensionPath, /[/\\]extensions[/\\]carven-lang\.carven-vscode-/);
    const grammar = await textMate(extension);

    const scopes = extension.packageJSON.contributes.semanticTokenScopes[0];
    assert.equal(scopes.language, 'carven');
    for (const selector of [
        'function',
        'function.defaultLibrary',
        'method',
        'method.defaultLibrary',
    ]) {
        assert.deepEqual(scopes.scopes[selector], ['entity.name.function.carven']);
    }
    assert.equal(scopes.scopes.variable, undefined);
    assert.deepEqual(scopes.scopes['variable.readonly.runtimeReadonly'], [
        'variable.other.readwrite',
        'entity.name.variable',
    ]);
    assert.equal(scopes.scopes['variable.readonly'], undefined);
    assert.equal(scopes.scopes.property, undefined);
    assert.deepEqual(scopes.scopes['property.defaultLibrary'], ['variable.other.property']);
    assert.deepEqual(scopes.scopes['property.declaration.defaultLibrary'], ['support.variable.property']);

    const workspace = vscode.workspace.workspaceFolders?.[0]?.uri;
    assert(workspace);
    const file = vscode.Uri.joinPath(workspace, 'main.cv');
    const helper = vscode.Uri.joinPath(workspace, 'helper.cv');
    const document = await vscode.workspace.openTextDocument(file);
    await vscode.window.showTextDocument(document);
    await extension.activate();
    assert.equal(document.languageId, 'carven');

    const member = wordAt(document.lineAt(3).text, 3, 'is_empty');
    const hover = await vscode.commands.executeCommand(
        'vscode.executeHoverProvider',
        file,
        member.start,
    );
    assert(
        hover.some(
            (entry) =>
                entry.range.isEqual(member) &&
                entry.contents.some((part) =>
                    part.value?.includes('fn Vector<usize>::is_empty(self) -> bool'),
                ),
        ),
        JSON.stringify(hover),
    );
    const provide = wordAt(document.lineAt(2).text, 2, 'provide');
    async function checkDefinition() {
        const definitions = await vscode.commands.executeCommand(
            'vscode.executeDefinitionProvider',
            file,
            provide.start,
        );
        assert(definitions.some((item) =>
            (item.targetUri ?? item.uri).toString() === helper.toString()
        ));
    }
    await checkDefinition();

    const completions = await vscode.commands.executeCommand(
        'vscode.executeCompletionItemProvider', file, provide.start.translate(0, 3),
    );
    assert(completions.items.some((item) => (item.label.label ?? item.label) === 'provide'));
    const semantic = await vscode.commands.executeCommand(
        'vscode.provideDocumentSemanticTokens', file,
    );
    assert(semantic?.data.length, 'VS Code received semantic tokens');
    const editor = vscode.window.activeTextEditor;
    assert(editor?.document === document);
    const broken = diagnosticsWhen(file, (values) =>
        values.some((value) => value.message.includes('missing_extension_probe')),
    );
    assert(await editor.edit((builder) => builder.replace(provide, 'missing_extension_probe')));
    const errors = await broken;
    const error = errors.find((value) => value.message.includes('missing_extension_probe'));
    assert(error.range.isEqual(wordAt(document.lineAt(2).text, 2, 'missing_extension_probe')));
    const restored = diagnosticsWhen(file, (values) => values.length === 0);
    assert(await editor.edit((builder) => builder.replace(error.range, 'provide')));
    await restored;
    const finalLine = document.lineCount - 1;
    const draft = 'const label = "😀"; enum Draft { Ready }';
    assert(await editor.edit((builder) => builder.insert(
        document.lineAt(finalLine).range.end, draft + '\r\nfn pending(',
    )));
    const symbols = await vscode.commands.executeCommand('vscode.executeDocumentSymbolProvider', file);
    const group = symbols.find((symbol) => symbol.name === 'Draft');
    const child = group?.children.find((symbol) => symbol.name === 'Ready');
    assert.equal(group?.kind, vscode.SymbolKind.Enum);
    assert.equal(child?.kind, vscode.SymbolKind.EnumMember);
    assert(child.selectionRange.isEqual(wordAt(draft, finalLine, 'Ready')));
    assert(group.range.contains(child.range));
    async function draftSymbol() {
        const items = await vscode.commands.executeCommand(
            'vscode.executeWorkspaceSymbolProvider', 'Draft',
        );
        return items.find((item) => item.name === 'Draft' && item.location.uri.toString() === file.toString());
    }
    const draftEntry = await draftSymbol();
    assert.equal(draftEntry?.kind, vscode.SymbolKind.Enum);
    assert(draftEntry.location.range.start.isEqual(group.selectionRange.start));
    assert(await editor.edit((builder) => builder.delete(new vscode.Range(
        new vscode.Position(finalLine, 0), document.lineAt(document.lineCount - 1).range.end,
    ))));
    assert.equal(await draftSymbol(), undefined, 'withdraw the unsaved workspace symbol');

    await vscode.commands.executeCommand('carven.reloadProject');

    await vscode.commands.executeCommand('workbench.action.files.newUntitledFile');
    const blank = vscode.window.activeTextEditor?.document;
    assert(blank?.isUntitled);
    const untitled = await vscode.languages.setTextDocumentLanguage(blank, 'carven');
    await checkDefinition();
    const closed = closedDocument(untitled);
    await vscode.commands.executeCommand('workbench.action.closeActiveEditor');
    await closed;
    await checkDefinition();

    await checkCraftSource(workspace);
    await checkConstantHover(workspace);
    const unfinishedCall = await checkUnfinishedCall(workspace);
    await checkNativeDeclaration(workspace);
    const dotCompletion = await checkEnumCompletion(workspace);
    await checkInstanceMethods(workspace);
    await checkImportPaths(workspace);
    await checkLocalReferences(workspace);
    await checkProjectReferences(workspace, document, provide);
    const scannerReferences = await checkScannerReferences();

    return {
        status: 'passed',
        extension: extension.packageJSON.version,
        vscode: vscode.version,
        grammar,
        semanticTokens: semantic.data.length / 5,
        diagnostics: 'cleared',
        craftSource: 'unsaved dependency, definition and hover',
        nativeDeclaration: 'completion, existing fn, private C++ entry hover and revert',
        unfinishedCall,
        constantHover: 'declaration, UTF-16 reference, field definition, unsaved edit and restore',
        memberCompletion: 'enum cases and unused record fields, signatures, UTF-16 edits, RHS scope, F12, unsaved dependency',
        dotCompletion,
        instanceMethods: 'applicable Method items, call insertion, F12, independent owners and unsaved rename',
        references: 'captures, shadowed closures, test bindings and unsaved rebinding',
        projectReferences: 'unopened caller, dirty dependency, repeated fields and unsaved receiver rebinding',
        scannerReferences,
        workspaceSymbol: draftEntry.name,
        outline: { parent: group.name, child: child.name, selection: child.selectionRange },
        untitled: untitled.uri.toString(),
    };
}

exports.run = async function () {
    const receipt = process.env.CARVEN_EDITOR_TEST_RESULT;
    assert(receipt);
    async function finish(result) {
        const pending = receipt + '.pending';
        await fs.writeFile(pending, JSON.stringify(result, null, 2) + '\n');
        await fs.rename(pending, receipt);
    }
    try {
        await finish(await testExtension());
    } catch (error) {
        await finish({ status: 'failed', error: error.stack });
        throw error;
    }
};
