
; dfiiBridge.il
;
; Starting the dfiiBridge server
;


;
; Common functions of dfiiBridge Servers and Clients
;
putd('__pyCaptureWarnings nil)
defmacro(__pyCaptureWarnings (@rest body)
    `let(((tempPort outstring()))
        unwindProtect(
            {
                let(((woport tempPort))
                    ,@body
                    ; next two lines are to force final warning to be flushed
                    warn("")
                    getWarn()
                )
                getOutstring(tempPort)
            }
            close(tempPort)
        )
    )
)

putd('__pyPropertyListToPython nil)
defun(__pyPropertyListToPython (propList)
    strcat("{"
        buildString(
            mapcar(lambda((key)
                sprintf(nil "'%s':%s" key __pySkillToPython(get(propList key))))
                propList->?)
        ",")
        "}"
    )
)

putd('__pySaveToVariableAndReturn nil)
defun(__pySaveToVariableAndReturn (thing)
    let((repr variableName split objectType address variableSymbol)
        repr = sprintf(nil "%L" thing)
        if(rexExecute(repr) then
            split = buildString(parseString(repr "_") "")
            split = parseString(split "@:")
            objectType = car(split)
            address = cadr(split)
            variableName = sprintf(nil "__py_%s_%s" objectType address)
            set(stringToSymbol(variableName) thing)
            sprintf(nil "Remote(%L)" variableName)
        else if(otherp(thing) then
            variableSymbol = gensym("__py_OTHER_")
            set(variableSymbol thing)
            sprintf(nil "Remote(%L)" symbolToString(variableSymbol))
        else if(portp(thing) then
            variableSymbol = gensym("__py_openfile_")
            set(variableSymbol thing)
            sprintf(nil "Remote(%L)" symbolToString(variableSymbol))
        else
            sprintf(nil "error(%L)" repr)
            printf("I COULD NOT PARSE %L\n" repr)
        )))
    )
)

putd('__pyListToPython nil)
defun(__pyListToPython (thing)
    strcat(
        "["
        buildString(mapcar('__pySkillToPython thing) ",")
        "]"
    )
)

putd('__pySkillToPython nil)
defun(__pySkillToPython (thing)
    if(thing == t then
        "True"
    else if(!thing then
        "None"
    else if(or(numberp(thing) stringp(thing)) then
        sprintf(nil "%L" thing)
    else if(symbolp(thing) then
        sprintf(nil "Symbol('%s')" thing)
    else if(listp(thing) then
        if(and(!car(thing) symbolp(cadr(thing))) then
            __pyPropertyListToPython(thing)
        else
            __pyListToPython(thing)
        )
    else
        rexCompile("^[_a-zA-Z]+[:@][x0-9a-fA-F]+$")
        __pySaveToVariableAndReturn(thing)
    )))))
)


putd('__pyReconstructSkillObjects nil)
defun(__pyReconstructSkillObjects (data)
    ; Idea taken from: https://community.cadence.com/cadence_technology_forums/f/custom-ic-skill/38215/search-and-replace-in-a-sub-list
    foreach(map remainder data
        cond(
            (listp(car(remainder))
                __pyReconstructSkillObjects(car(remainder))
            )
            (type(car(remainder))=='symbol
                when(substring(symbolToString(car(remainder)) 1 4)=="__py"
                    rplaca(remainder symeval(car(remainder)))
                )
            )
        )
    )
	data
)

; Stop already running server
(when getd('DfiiBridge_killServer)
    DfiiBridge_killServer()
)

let((_executable)

    ; Construct executable
    _executable = getShellEnvVar("DFIIBRIDGE_DFII_SERVER") ; execute python server

    putd('__pyOnDataServer nil)
    defun(__pyOnDataServer (id data)
        printf("%s\n" data)
    )

    putd('__pyOnErrorServer nil)
    defun(__pyOnErrorServer (id data)

        (if substring(data 1 1)==">" then
            data = substring(data 2)
            foreach(line parseString(data "\n")
                let((result capturedWarning pythonCode)

                    ; Save exiting virtuoso
                    when( line == "safeExit( )"
                        ipcWriteProcess(id sprintf(nil "success True\n"))
                        hiRegTimer( "DfiiBridge_killServer() exit(0)" 10 )
                        return()
                    )

                    capturedWarning = __pyCaptureWarnings(errset(result=evalstring(line)))
                    if((DfiiBridgeServer.logCommands > 0) then
                        printf("Command: '%L' -> Result: '%L'\n" line result)
                    )
                    if((errset.errset) then
                        printf("command %L resulted in error %L\n" line errset.errset)
                        ipcWriteProcess(id sprintf(nil "failure %L\n" errset.errset))
                    else
                        pythonCode = __pySkillToPython(result)
                        if((capturedWarning != "" && capturedWarning != "*WARNING* ") then
                            pythonCode = sprintf(nil "warning(%L, %s)" capturedWarning pythonCode)
                        )
                        if((DfiiBridgeServer.logCommands > 0) then
                            printf("Sending back: '%L'\n" pythonCode)
                        )
                        ipcWriteProcess(id sprintf(nil "success %s\n" pythonCode))
                    )
                )
            )
        else
            fprintf(stderr "ERROR %s\n" data)
        )
    )

    putd('__pyOnFinishServer nil)
    defun(__pyOnFinishServer (_ data)
        printf("server was stopped with code %L\n" data)
        DfiiBridgeServer.ipc = nil
    )

    putd('DfiiBridge_killServer nil)
    defun(DfiiBridge_killServer ()
        if(!DfiiBridgeServer.ipc then
            printf("server was not running\n")
            t
        else
            ; send interrupt signal to process, not kill (otherwise it cannot shut itself down)
            ipcSignalProcess( DfiiBridgeServer.ipc 'INT )
            ; wait for process to exit, maximum 60sec, print interval 5sec
            ipcWait( DfiiBridgeServer.ipc 5 60 )
            t
        )
    )

    putd('DfiiBridge_startServer nil)
    defun(DfiiBridge_startServer (@key (timeout nil))
        if(DfiiBridgeServer.ipc then
            fprintf(stderr, "server is already running\n")
            nil
        else
            let(((executableWithArgs DfiiBridgeServer.exe))
                if(timeout then
                    executableWithArgs = sprintf(nil "%s --timeout %L" executableWithArgs timeout)
                )
                executableWithArgs = sprintf(nil "%s" executableWithArgs)
                printf("Execute: %s\n" executableWithArgs)
                DfiiBridgeServer.ipc = ipcBeginProcess(executableWithArgs "" '__pyOnDataServer '__pyOnErrorServer '__pyOnFinishServer)
                t
            )
        )
    )

    DfiiBridgeServer.ipc = nil
    DfiiBridgeServer.exe = _executable
    DfiiBridgeServer.hostname = nil
    DfiiBridgeServer.port = nil
    DfiiBridgeServer.logCommands = 0
)

regExitBefore('DfiiBridge_killServer)

DfiiBridge_startServer()
