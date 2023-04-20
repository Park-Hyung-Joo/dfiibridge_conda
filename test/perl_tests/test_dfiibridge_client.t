
package DfiiBridgeClientTests;

use boolean;
use Data::Compare;
use JSON;
use Sys::Hostname;

use DfiiBridgeCore;
use File::Tempdir;

use Time::HiRes;

use Test::More;
use Test::Exception;
use base qw(Test::Class);

my $dummySession = nil;
my $userHomePath = nil;

sub setup : Test(setup) 
{
    $dummySession = new DfiiBridgeCore::Session("Dummy", 13, "noKey");
    $userHomePath = File::Tempdir->new();
    $ENV{'HOME'} = $userHomePath->name;
}


sub teardown : Tests(teardown)
{
    $dummySession = nil;
};

sub test_constructor : Test(3) 
{

    $aClient = new DfiiBridgeCore::DfiiBridgeClient();
    ok(defined $aClient);
    
    is($aClient->get_origin_session()->is_valid(), '');    

    $connected_sessions = $aClient->get_connected_sessions();
    is(DfiiBridgeCorec::SessionVector_empty($connected_sessions), true);
}

sub test_set_origin_session : Test(4) 
{
    $aClient = new DfiiBridgeCore::DfiiBridgeClient();
    ok(defined $aClient);
    
    is($aClient->get_origin_session()->is_valid(), '');    
    lives_ok{$aClient->set_origin_session($dummySession)};
    ok($dummySession, $aClient->get_origin_session());
}


sub test_connect_to_endpoint : Test(12) 
{
    $aServer = new DfiiBridgeCore::DfiiBridgeServer();
    ok(defined $aServer);
    lives_ok{$aServer->listen_async()};

    Time::HiRes::sleep(0.2);

    $csm = new DfiiBridgeCore::CoreSessionManager();
    ok(defined $csm );

    $aSession = nil;
    lives_ok{$aSession = $csm->get_session($aServer->get_hostname(), $aServer->get_port())};

    $aClient = new DfiiBridgeCore::DfiiBridgeClient();
    ok(defined $aClient);

    {
        lives_ok{$aClient->connect_to_endpoint($aSession)};
        $connected_sessions = $aClient->get_connected_sessions();

        is(DfiiBridgeCorec::SessionVector_size($connected_sessions), 1);
    }

    {
        lives_ok{$aClient->clear_endpoints()};
        $connected_sessions = $aClient->get_connected_sessions();
        is(DfiiBridgeCorec::SessionVector_empty($connected_sessions), true);

        $session_vector = new DfiiBridgeCore::SessionVector();
        $session_vector->push($aSession);

        is($session_vector->size(), 1);
        
        lives_ok{$aClient->connect_to_endpoints($session_vector)};
        $connected_sessions = $aClient->get_connected_sessions();

        is(DfiiBridgeCorec::SessionVector_size($connected_sessions), 1);
    }

}

Test::Class->runtests;