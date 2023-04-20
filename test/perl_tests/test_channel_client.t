package ChannelClientTests;

use boolean;
use Data::Compare;
use Sys::Hostname;

use DfiiBridgeCore;
use File::Tempdir;

use Test::More;
use Test::Exception;
use base qw(Test::Class);

my $dummyServer = nil;
my $dummySession = nil;


sub setup : Test(setup)
{
    $dummyServer = DfiiBridgeCorec::new_ChannelServer();
    $dummySession = new DfiiBridgeCore::Session("Dummy", 13, "noKey");
    $dummyServer->bind_free_port();

}

sub teardown : Tests(teardown)
{
    DfiiBridgeCorec::Channel_close($dummyServer);
    $dummyServer = nil;
    $dummySession = nil;
};

sub test_constructor : Test(12)
{
    ok(defined $dummyServer);

    {
        $myClient = DfiiBridgeCorec::new_ChannelClient();
        ok(defined $myClient);

        is(DfiiBridgeCorec::ChannelClient_get_target_key($myClient), "");
        is(DfiiBridgeCorec::Channel_get_hostname($myClient), hostname);
        is(DfiiBridgeCorec::ChannelClient_get_target_hostname($myClient), "");
        is(DfiiBridgeCorec::ChannelClient_get_target_key($myClient), "");
        is(DfiiBridgeCorec::ChannelClient_get_target_port($myClient), -1);

        $target_session = DfiiBridgeCorec::ChannelClient_get_target_session($myClient);
        is($target_session->is_valid(), '');

    }

    {
        $myClient = DfiiBridgeCorec::new_ChannelClient($dummySession);
        ok(defined $myClient);

        is(DfiiBridgeCorec::ChannelClient_get_target_hostname($myClient), "Dummy");
        is(DfiiBridgeCorec::ChannelClient_get_target_port($myClient), 13);
    }

};

sub test_bad_connect : Test(8)
{
    {
        $myClient = DfiiBridgeCorec::new_ChannelClient();
        ok(defined $myClient);

        throws_ok{$myClient->connect()} "/connect: No valid target_session given at/";

        is(DfiiBridgeCorec::ChannelClient_get_target_key($myClient), "");
        is(DfiiBridgeCorec::ChannelClient_get_target_port($myClient), -1);
    }

    {
        my $connect_str = "tcp://veryverybadstringEXawDrZVC:93029";
        $myClient = DfiiBridgeCorec::new_ChannelClient();
        ok(defined $myClient);

        throws_ok{$myClient->connect($connect_str)} "/Failed to connect to the given connection string: tcp://veryverybadstringEXawDrZVC:93029/";

        is(DfiiBridgeCorec::ChannelClient_get_target_key($myClient), "");
        is(DfiiBridgeCorec::ChannelClient_get_target_port($myClient), -1);
    }
};

sub test_connect : Test(8)
{
    ok($dummyServer);
    $aSession = new DfiiBridgeCore::Session($dummyServer->get_hostname(), $dummyServer->get_port(), "myKey");

    $myClient = DfiiBridgeCorec::new_ChannelClient($aSession);
    ok(defined $myClient);

    is(DfiiBridgeCorec::ChannelClient_connected_get($myClient), '');
    lives_ok{$myClient->connect()};

    is(DfiiBridgeCorec::ChannelClient_connected_get($myClient), 1);
    is(DfiiBridgeCorec::ChannelClient_get_target_hostname($myClient), $dummyServer->get_hostname());
    is(DfiiBridgeCorec::ChannelClient_get_target_port($myClient), $dummyServer->get_port());
    is(DfiiBridgeCorec::ChannelClient_get_target_key($myClient), "myKey");
};


sub test_reconnect : Test(11)
{
    {
        # verify that an exception is thrown, when the client wasn't connected before
        $myClient = DfiiBridgeCorec::new_ChannelClient();
        ok(defined $myClient);

        throws_ok{$myClient->reconnect()} "/RuntimeError reconnect: Socket operation on non-socket/";
        is(DfiiBridgeCorec::ChannelClient_connected_get($myClient), '');
    }

    {

        ok($dummyServer);
        $aSession = new DfiiBridgeCore::Session($dummyServer->get_hostname(), $dummyServer->get_port(), "myKey");

        $myClient = DfiiBridgeCorec::new_ChannelClient($aSession);
        ok(defined $myClient);

        is(DfiiBridgeCorec::ChannelClient_connected_get($myClient), '');
        # connect the client to the dummy server and verify that the client is connected.
        lives_ok{$myClient->connect()};
        is(DfiiBridgeCorec::ChannelClient_connected_get($myClient), 1);

        $endpoint_after_first_connect = DfiiBridgeCorec::ChannelClient_endpoint_get($myClient);

        # verify that the client is connected to to the same endpoint when we call reconnect
        lives_ok{$myClient->reconnect()};
        is(DfiiBridgeCorec::ChannelClient_connected_get($myClient), 1);
        is($endpoint_after_first_connect, DfiiBridgeCorec::ChannelClient_endpoint_get($myClient));
    }
};

sub test_set_target_session : Test(9)
{
    $myClient = DfiiBridgeCorec::new_ChannelClient();
    ok(defined $myClient);

    is(DfiiBridgeCorec::ChannelClient_get_target_hostname($myClient), "");
    is(DfiiBridgeCorec::ChannelClient_get_target_key($myClient), "");
    is(DfiiBridgeCorec::ChannelClient_get_target_port($myClient), -1);

    $tSession = new DfiiBridgeCore::Session("myTestHost", 7171, "goodTesting");
    ok(defined $tSession);

    lives_ok{$myClient->set_target_session($tSession)};

    is(DfiiBridgeCorec::ChannelClient_connected_get($myClient), "");
    is(DfiiBridgeCorec::ChannelClient_endpoint_get($myClient), "");
    ok($tSession, $myClient->get_target_session());
}

sub test_send_string : Test(9)
{
    {
        # we expect that an exception is thrown when the channel client isn't connected
        $myClient = DfiiBridgeCorec::new_ChannelClient();
        ok(defined $myClient);

        throws_ok{$myClient->send_string("Lorem ipsum dolor sit amet")} "/Client should be connected first/";
        is(DfiiBridgeCorec::ChannelClient_connected_get($myClient), "");
    }

    {

        ok($dummyServer);
        $aSession = new DfiiBridgeCore::Session($dummyServer->get_hostname(), $dummyServer->get_port(), "myKey");

        $myClient = DfiiBridgeCorec::new_ChannelClient($aSession);
        ok(defined $myClient);

        lives_ok{$myClient->connect()};
        is(DfiiBridgeCorec::ChannelClient_connected_get($myClient), 1);
        lives_ok{$myClient->send_string("payload to send ")};
        is(DfiiBridgeCorec::ChannelClient_connected_get($myClient), 1);

  }

}

sub test_recv_string : Test(9)
{
     {
        # we expect that an exception is thrown when the channel client isn't connected
        $myClient = DfiiBridgeCorec::new_ChannelClient();
        ok(defined $myClient);

        $answer = nil;
        throws_ok{$answer = $myClient->recv_string()} "/Client should be connected first/";
        is($answer, nil);
    }


}



Test::Class->runtests;