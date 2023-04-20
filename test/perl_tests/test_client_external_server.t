package ClientExternalServerTests;

use boolean;
use Data::Compare;
use Env;
use Sys::Hostname;

use DfiiBridgeCore;
use File::Tempdir;
use Time::HiRes;

use Proc::Background;
use Test::More;
use Test::Exception;
use base qw(Test::Class);


my $testServer = nil;
my $userHomePath = nil;

sub setup : Test(setup)
{
    $userHomePath = File::Tempdir->new();
    $ENV{'HOME'} = $userHomePath->name;
    $perl_test_dir = $ENV{'PERL_TESTS'};

    $tmp = $userHomePath->name;
    $command = "python3 ${perl_test_dir}/testEchoServer.py --session_root=${tmp}/.dfiiBridge";
    $testServer = Proc::Background->new({autoterminate => 1}, $command);

    # wait until the test server has written his session file
    Time::HiRes::sleep(2);
}

sub teardown : Test(teardown)
{
    if ($testServer->alive)
    {
        $testServer->die();
    }
}

sub test_call_test_server : Test(10)
{
    $used_session_root = $userHomePath->name ."/.dfiiBridge/";
    $csm = new DfiiBridgeCore::CoreSessionManager();

    ok(defined $csm );
    lives_ok{$csm->set_root_directory($used_session_root)};
    is($used_session_root, $csm->get_root_directory());

    $connected_sessions = new DfiiBridgeCore::SessionVector();
    lives_ok{$connected_sessions = $csm->find_sessions(true)};
    is(DfiiBridgeCorec::SessionVector_size($connected_sessions), 1);

    $aClient = new DfiiBridgeCore::DfiiBridgeClient();
    ok(defined $aClient);

    lives_ok{$aClient->connect_to_endpoints($connected_sessions)};

    $results = nil;
    $args = new DfiiBridgeCore::Svector();
    DfiiBridgeCorec::Svector_push($args, "Infineon Technologies AG");
    lives_ok{$results = $aClient->execute("echo_callback", $args, true, -1)} ;

    $results = new DfiiBridgeCore::Svector($results);
    is(DfiiBridgeCorec::Svector_size($results), 1);
    is(DfiiBridgeCorec::Svector_get($results, 0), "Infineon Technologies AG")
};

Test::Class->runtests;
