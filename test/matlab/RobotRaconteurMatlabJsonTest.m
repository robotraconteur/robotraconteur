function RobotRaconteurMatlabJsonTest(url)
% Round trips values through RobotRaconteur.JsonEncodeValue, JsonDecodeValue,
% JsonEncodeDocument and JsonDecodeDocument. With url, the address of
% RobotRaconteurTestService2, also tests the client option with the types the
% client pulled

    robdef = sprintf([ ...
        'service experimental.json_matlab_test\n' ...
        'stdver 0.10\n' ...
        'enum testenum\n' ...
        '    a = 1,\n' ...
        '    b = 5\n' ...
        'end\n' ...
        'struct teststruct\n' ...
        '    field string s\n' ...
        '    field double[] d\n' ...
        '    field int32 i\n' ...
        '    field testenum e\n' ...
        'end\n' ...
        'object testobj\n' ...
        '    property double p\n' ...
        'end\n']);
    if ~any(strcmp(RobotRaconteur.GetRegisteredServiceTypes(), 'experimental.json_matlab_test'))
        RobotRaconteur.RegisterServiceType(robdef);
    end
    ns = 'experimental.json_matlab_test';

    % Numbers
    assert(strcmp(RobotRaconteur.JsonEncodeValue(1.5, 'double'), '1.5'));
    assert(RobotRaconteur.JsonDecodeValue('1.5', 'double') == 1.5);
    a = int32([1;2;3]);
    j = RobotRaconteur.JsonEncodeValue(a, 'int32[]');
    assert(strcmp(j, '[1,2,3]'));
    a2 = RobotRaconteur.JsonDecodeValue(j, 'int32[]');
    assert(isa(a2, 'int32'));
    assert(isequal(a2(:), a(:)));

    m = reshape(1:6, 2, 3);
    m2 = RobotRaconteur.JsonDecodeValue(RobotRaconteur.JsonEncodeValue(m, 'double[*]'), 'double[*]');
    assert(isequal(m2, m));

    % Strings and containers
    s = 'hello é';
    j = RobotRaconteur.JsonEncodeValue(s, 'string');
    assert(strcmp(RobotRaconteur.JsonDecodeValue(j, 'string'), s));
    l = RobotRaconteur.JsonDecodeValue(RobotRaconteur.JsonEncodeValue({'a';'b'}, 'string{list}'), 'string{list}');
    assert(isequal(l(:), {'a';'b'}));

    % Named types
    assert(RobotRaconteur.JsonDecodeValue(RobotRaconteur.JsonEncodeValue(int32(5), [ns '.testenum']), ...
        [ns '.testenum']) == 5);
    st = struct('s', 'abc', 'd', [1;2], 'i', int32(7), 'e', int32(5));
    j = RobotRaconteur.JsonEncodeValue(st, [ns '.teststruct']);
    st2 = RobotRaconteur.JsonDecodeValue(j, [ns '.teststruct']);
    assert(strcmp(st2.s, 'abc'));
    assert(isequal(st2.d(:), [1;2]));
    assert(st2.i == 7);
    assert(st2.e == 5);

    % Documents
    doc = RobotRaconteur.JsonEncodeDocument(st, [ns '.teststruct']);
    [st3, type3] = RobotRaconteur.JsonDecodeDocument(doc);
    assert(strcmp(type3, [ns '.teststruct']));
    assert(strcmp(st3.s, 'abc'));
    assert(isequal(st3.d(:), [1;2]));
    [d4, type4] = RobotRaconteur.JsonDecodeDocument(RobotRaconteur.JsonEncodeDocument([1;2;3], 'double[]'));
    assert(strcmp(type4, 'double[]'));
    assert(isequal(d4(:), [1;2;3]));

    % Options
    d = [1;2;3];
    assert(~isempty(strfind(RobotRaconteur.JsonEncodeValue(d, 'double[]', struct('use_base64', true)), '$b64value')));
    assert(~isempty(strfind(RobotRaconteur.JsonEncodeValue(d, 'double[]', ...
        struct('base64_array_length_threshold', 2)), '$b64value')));
    assert(isempty(strfind(RobotRaconteur.JsonEncodeValue(d, 'double[]', ...
        struct('base64_array_length_threshold', 3)), '$b64value')));
    assert(any(RobotRaconteur.JsonEncodeDocument(d, 'double[]', struct('indent', 2)) == sprintf('\n')));
    assert(~isempty(strfind(RobotRaconteur.JsonEncodeDocument(int32(5), [ns '.testenum'], ...
        struct('embed_service_definitions', true)), '$robotraconteur-robdef')));

    % Errors
    failed = false;
    try
        RobotRaconteur.JsonDecodeValue('[1,', 'double[]');
    catch
        failed = true;
    end
    assert(failed);

    % Types pulled by a client
    if nargin >= 1
        c = RobotRaconteur.ConnectService(url);
        t = 'com.robotraconteur.testing.TestService3.testenum1';
        o = struct('client', c);
        j = RobotRaconteur.JsonEncodeValue(int32(-2), t, o);
        assert(strcmp(j, '-2'));
        assert(RobotRaconteur.JsonDecodeValue(j, t, o) == -2);
        doc = RobotRaconteur.JsonEncodeDocument(int32(-2), t, struct('client', c, 'embed_service_definitions', true));
        assert(~isempty(strfind(doc, '$robotraconteur-robdef')));
        [v, t2] = RobotRaconteur.JsonDecodeDocument(doc, o);
        assert(v == -2);
        assert(strcmp(t2, t));
        if ~any(strcmp(RobotRaconteur.GetRegisteredServiceTypes(), 'com.robotraconteur.testing.TestService3'))
            failed = false;
            try
                RobotRaconteur.JsonEncodeValue(int32(-2), t);
            catch
                failed = true;
            end
            assert(failed);
        end
        failed = false;
        try
            RobotRaconteur.JsonEncodeValue(1, 'double', struct('client', 1));
        catch
            failed = true;
        end
        assert(failed);
        RobotRaconteur.DisconnectService(c);
    end

    disp('RobotRaconteurMatlabJsonTest passed');
end
