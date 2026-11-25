const assert = require('node:assert/strict');

function validateCol({original, live, fields, sourceCcm, ccm, originalHeights, heights, sha256}) {
    assert.equal(original.toString('ascii', 0, 4), 'COLL');
    assert.equal(original.readUInt32LE(4), 11);
    assert.equal(original.readUInt32LE(8), original.length);
    const count = original.readUInt32LE(12);
    assert.equal(count, 4);
    const expected = Buffer.from(original.subarray(16));
    const chunks = [];
    for (let i = 0; i < count; i++) {
        const offset = expected.readUInt32LE(4 * i);
        const size = expected.readUInt32LE(offset);
        const type = expected.readUInt16LE(offset + 4);
        const entries = expected.readUInt16LE(offset + 6);
        assert.equal(offset, i ? chunks[i - 1].end : 4 * count);
        assert(size >= 8 && offset + size <= expected.length);
        chunks.push({offset, size, type, entries, end: offset + size});
    }
    assert.equal(chunks.at(-1).end, expected.length);
    assert.deepEqual(chunks.map(chunk => chunk.type), [2, 8, 7, 15]);
    assert.equal(live.length, expected.length);
    const [base, surfaces, type7, type8, positions, begin, active, positionCount,
        ccmBase, ccmCount, ccmTable] = fields;
    assert.equal(surfaces - base, chunks[0].offset + 8);
    assert.equal(type8 - base, chunks[1].offset);
    assert.equal(type7 - base, chunks[2].offset);
    assert.equal(positions - base, chunks[3].offset);
    assert.equal(begin - positions, 8);
    assert.equal(active - begin, 0);
    assert.equal(positionCount, chunks[3].entries);
    assert.equal(chunks[0].size, 8 + chunks[0].entries * 8);
    assert.equal(chunks[3].size, 8 + positionCount * 36);
    let surfaceByte6Defaults = 0;
    let surfaceByte7Defaults = 0;
    for (let i = 0; i < chunks[0].entries; i++) {
        const entry = surfaces - base + 8 * i;
        if (expected[entry + 6] === 0) {
            expected[entry + 6] = 1;
            surfaceByte6Defaults++;
        }
        if (expected[entry + 7] === 0) {
            expected[entry + 7] = 31;
            surfaceByte7Defaults++;
        }
    }
    assert(live.equals(expected), 'COL payload differs beyond the original type-2 defaults');
    assert(heights.equals(originalHeights));
    assert.equal(heights.length, positionCount * 4);

    assert.equal(ccmCount, sourceCcm.readUInt32LE(4));
    assert.equal(ccm.length, 8 + 28 * ccmCount);
    assert.equal(ccmTable - ccmBase, 8);
    assert(ccm.subarray(0, 8).equals(sourceCcm.subarray(0, 8)));
    const fieldsBefore = [];
    const fieldsAfter = [];
    const indices = [];
    for (let i = 0; i < ccmCount; i++) {
        const offset = 8 + i * 28;
        fieldsBefore.push(sourceCcm.toString('hex', offset, offset + 24));
        fieldsAfter.push(ccm.toString('hex', offset, offset + 24));
        const index = ccm.readInt32LE(offset + 24);
        assert(index >= 0 && index < positionCount, 'CCM references a sample outside type 15');
        assert(i === 0 || index >= indices[i - 1], 'CCM sample indices are unordered');
        indices.push(index);
    }
    assert.deepEqual(fieldsAfter.sort(), fieldsBefore.sort());
    return {
        fileHeaderBytes: 16,
        payloadBytes: live.length,
        chunks,
        surfaceByte6Defaults,
        surfaceByte7Defaults,
        type15Stride: 36,
        ccmStride: 28,
        ccmIndices: indices,
        ccmBlockIndices: indices.map(index => index >> 3),
        colPayloadSha256: sha256(live),
        ccmPayloadSha256: sha256(ccm),
        heightsSha256: sha256(heights),
    };
}

module.exports = validateCol;
