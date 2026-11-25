"""Add the dedicated-only grid hooks at PE-pinned native boundaries."""


def instrument(source, part, read_pe, *, host=False):
    if part not in ('nfs3hp.7.cpp', 'nfs3hp.30.cpp'):
        return source

    def insert(pc, encoding, block):
        nonlocal source
        marker = f'    // {pc:08x}  {encoding} '
        if source.count(marker) != 1 or read_pe(pc, len(encoding) // 2).hex() != encoding:
            raise ValueError(f'NET-IPX-18A unexpected native grid boundary {pc:#x}')
        source = source.replace(marker, block + marker)

    if part == 'nfs3hp.7.cpp':
        insert(0x42ba00, '51', '    const unsigned nativeGridSlot = cpu.eax;\n')
        insert(0x42ba51, 'e84a32feff',
               '    ipx18a::useOppositeLane(app, cpu, nativeGridSlot);\n')
        insert(0x42bc34, '8d048d00000000',
               '    ipx18a::preserveLongitudinalOffset(app, cpu);\n')
        insert(0x42be18, '8b45fc', '    ipx18a::observePlacement(app, cpu);\n')

        # The original file branch reads exactly 12 records. Keep the stock
        # reads and route the new rows through the stock generator after close.
        guard = '    if (ipx17b::generatedGridRows(app) > ipx16b::stockGridRows) {'
        if source.count(guard) != 2:
            raise ValueError('NET-IPX-18A expected the file and placement guards')
        source = source.replace(guard,
            '    if (ipx17b::generatedGridRows(app) > ipx16b::stockGridRows &&\n'
            '        !ipx18a::compactCount(app, cpu)) {', 1)
        insert(0x42bc1c, 'eb44',
               '    if (ipx18a::compactCount(app, cpu)) {\n'
               '        cpu.ecx = ipx18a::stockAnchors;\n'
               '        goto L_0x0042bc22;\n'
               '    }\n')
        bound = 'ipx17b::generatedGridRows(app)'
        marker = '    // 0042bc22  83f90c '
        first = source.index(marker)
        end = source.index('    // ', first + len(marker))
        code = source[first:end]
        if code.count(bound) != 1 or read_pe(0x42bc22, 3).hex() != '83f90c':
            raise ValueError('NET-IPX-18A unexpected generated-grid bound')
        source = (source[:first] + code.replace(bound,
                  '(ipx18a::compactCount(app, cpu) ? ipx18a::compactCount(app, cpu) : ' + bound + ')')
                  + source[end:])
    elif host:
        insert(0x4c5f18, 'b405', '    ipx18a::publishGridDraw(app, cpu);\n')
    else:
        return source
    return '#include "ipx18a_grid.h"\n' + source
